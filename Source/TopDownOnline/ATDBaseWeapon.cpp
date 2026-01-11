#include "ATDBaseWeapon.h"
#include "Net/UnrealNetwork.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "TDCharacter.h"
#include "TDAmmoComponent.h"

ATDBaseWeapon::ATDBaseWeapon()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    SetReplicateMovement(true);

    Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
    RootComponent = Mesh;

    MuzzleLocation = CreateDefaultSubobject<USceneComponent>(TEXT("MuzzleLocation"));
    MuzzleLocation->SetupAttachment(Mesh);
}

void ATDBaseWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    // —юда добавл€ютс€ переменные DOREPLIFETIME, если они по€в€тс€
}

void ATDBaseWeapon::Fire(const FVector& TargetPoint)
{
    Server_HandleFire(TargetPoint);
}

bool ATDBaseWeapon::Server_HandleFire_Validate(FVector TargetPoint) { return true; }

void ATDBaseWeapon::Server_HandleFire_Implementation(FVector TargetPoint)
{
    ATDCharacter* OwnerChar = Cast<ATDCharacter>(GetOwner());
    if (!OwnerChar || !OwnerChar->AmmoComponent) return;

    if (OwnerChar->AmmoComponent->CurrentClipAmmo <= 0 || OwnerChar->AmmoComponent->bIsReloading) return;

    OwnerChar->AmmoComponent->ConsumeAmmo();

    FVector Start = MuzzleLocation->GetComponentLocation();
    FVector Direction = (TargetPoint - Start).GetSafeNormal();
    FVector End = Start + (Direction * FireRange);

    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    Params.AddIgnoredActor(OwnerChar);

    bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
    FVector ActualEndPoint = bHit ? Hit.ImpactPoint : End;

    if (bHit)
    {
        HandleHit(Hit, Direction);
    }

    Multicast_PlayFireEffects(ActualEndPoint);
}

void ATDBaseWeapon::HandleHit(const FHitResult& Hit, const FVector& ShootDir)
{
    AActor* HitActor = Hit.GetActor();
    if (HitActor && HasAuthority())
    {
        UGameplayStatics::ApplyPointDamage(HitActor, Damage, ShootDir, Hit, GetInstigatorController(), this, nullptr);
    }
}

void ATDBaseWeapon::Multicast_PlayFireEffects_Implementation(FVector ActualEndPoint)
{
    FVector Start = MuzzleLocation->GetComponentLocation();
    DrawDebugLine(GetWorld(), Start, ActualEndPoint, FColor::Yellow, false, 0.1f, 0, 1.5f);
}