#include "ATDPickupItem.h"
#include "Components/SphereComponent.h"
#include "TDCharacter.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Engine/Engine.h"

ATDPickupItem::ATDPickupItem()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // Спим при старте
	bReplicates = true;
	SetReplicateMovement(true); // Синхронизируем позицию

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	RootComponent = CollisionSphere;
	CollisionSphere->SetSphereRadius(10.f);
	// Важно: переключаем на OverlapAll, чтобы сфера точно ловила пересечения
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	MagnetSphere = CreateDefaultSubobject<USphereComponent>(TEXT("MagnetSphere"));
	MagnetSphere->SetupAttachment(RootComponent);
	MagnetSphere->SetSphereRadius(600.f);
	MagnetSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(RootComponent);
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ItemMesh->SetRelativeScale3D(FVector(0.1f, 0.1f, 0.1f));
}

void ATDPickupItem::BeginPlay()
{
	Super::BeginPlay();

	MagnetSphere->OnComponentBeginOverlap.AddDynamic(this, &ATDPickupItem::OnMagnetBeginOverlap);
	MagnetSphere->OnComponentEndOverlap.AddDynamic(this, &ATDPickupItem::OnMagnetEndOverlap);

	if (HasAuthority())
	{
		Multicast_ApplyEffect();
	}
}

void ATDPickupItem::OnRep_Owner() { Super::OnRep_Owner(); }

void ATDPickupItem::OnMagnetBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ATDCharacter* Char = Cast<ATDCharacter>(OtherActor);
	if (Char)
	{
		PlayersInRange++;
		SetActorTickEnabled(true); // Просыпаемся
	}
}

void ATDPickupItem::OnMagnetEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (Cast<ATDCharacter>(OtherActor))
	{
		PlayersInRange = FMath::Max(0, PlayersInRange - 1);
		if (PlayersInRange == 0)
		{
			SetActorTickEnabled(false); // Засыпаем
		}
	}
}

void ATDPickupItem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// --- 1. Поиск цели (работает и на Клиенте, и на Сервере) ---
	TArray<AActor*> OverlappingActors;
	MagnetSphere->GetOverlappingActors(OverlappingActors, ATDCharacter::StaticClass());

	ATDCharacter* BestTarget = nullptr;
	float ClosestDist = AttractionRadius;

	for (AActor* Actor : OverlappingActors)
	{
		ATDCharacter* Char = Cast<ATDCharacter>(Actor);
		if (!Char) continue;

		if (LootMode == ELootMode::Targeted && GetOwner() != Char) continue;

		float Dist = FVector::Dist(GetActorLocation(), Char->GetActorLocation());
		if (Dist < ClosestDist)
		{
			ClosestDist = Dist;
			BestTarget = Char;
		}
	}

	if (BestTarget)
	{
		// --- 2. Магнитное движение (Визуально для всех) ---
		FVector NewLoc = FMath::VInterpTo(GetActorLocation(), BestTarget->GetActorLocation(), DeltaTime, MagnetSpeed / 100.f);
		SetActorLocation(NewLoc);

		// --- 3. Логика подбора разделена ---

		// ЧАСТЬ А: КЛИЕНТ (Визуал)
		// Если мы локальный игрок и предмет совсем рядом — прячем его, чтобы было красиво и быстро
		if (BestTarget->IsLocallyControlled() && ClosestDist < 60.f)
		{
			if (!IsHidden())
			{
				SetActorHiddenInGame(true);
				// Здесь можно проиграть звук подбора: UGameplayStatics::PlaySound2D(...)
			}
		}

		// ЧАСТЬ Б: СЕРВЕР (Логика)
		// Сервер сам видит, что предмет близко, и начисляет патроны
		if (HasAuthority() && ClosestDist < 80.f) // Дистанция чуть больше клиентской, чтобы наверняка
		{
			GiveAmmoToPlayer(BestTarget);
		}
	}
}

// Эту функцию удалять не надо из .h, но RPC Server_TryPickup нам больше не нужен
void ATDPickupItem::GiveAmmoToPlayer(ATDCharacter* Target)
{
	// Эта функция выполняется только если HasAuthority() (проверка уже была в Tick)
	if (Target)
	{
		// 1. Даем патроны (функция в Character сама разберется с репликацией инвентаря)
		Target->AddAmmo(AmmoType, Amount);

		// 2. Уничтожаем предмет
		Destroy();

		// Для отладки
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, TEXT("SERVER: Item Picked Up!"));
	}
}

// Остальные функции без изменений...
void ATDPickupItem::Server_TryPickup_Implementation(ATDCharacter* Picker) { /* Больше не используется */ }
void ATDPickupItem::NM_RestoreVisibility_Implementation() { SetActorHiddenInGame(false); }
void ATDPickupItem::Multicast_ApplyEffect_Implementation()
{
	UNiagaraSystem* SelectedEffect = nullptr;
	switch (ItemMode)
	{
	case EPickupItemMode::Rare: SelectedEffect = RareEffectTemplate; break;
	case EPickupItemMode::Epic: SelectedEffect = EpicEffectTemplate; break;
	default: break;
	}

	if (SelectedEffect)
	{
		PickupEffectComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(SelectedEffect, RootComponent, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
	}
}

void ATDPickupItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDPickupItem, LootMode);
}