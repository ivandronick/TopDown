#include "ATDTargetDummy.h"
#include "Components/StaticMeshComponent.h"
#include "TDHealthComponent.h"
#include "ATDPickupItem.h"
#include "DrawDebugHelpers.h"

ATDTargetDummy::ATDTargetDummy()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	// Настраиваем коллизию, чтобы оружие могло попасть по мишени
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));

	HealthComponent = CreateDefaultSubobject<UTDHealthComponent>(TEXT("HealthComponent"));
}

void ATDTargetDummy::BeginPlay()
{
	Super::BeginPlay();

	if (HealthComponent)
	{
		// Подписываемся на событие смерти компонента здоровья
		HealthComponent->OnDeath.AddDynamic(this, &ATDTargetDummy::HandleDeath);
	}
}

void ATDTargetDummy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (HealthComponent)
	{
		FVector TextLocation = GetActorLocation() + FVector(0, 0, 150.f);
		FString HPStatus = FString::Printf(TEXT("HP: %.0f / %.0f"),
			HealthComponent->GetHealth(),
			HealthComponent->GetMaxHealth());

		// Рисуем текст прямо в мире
		DrawDebugString(GetWorld(), TextLocation, HPStatus, nullptr, FColor::Red, 0.01f, true, 1.2f);
	}
}

void ATDTargetDummy::SpawnLoot()
{
	if (!LootClass || !HasAuthority()) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ATDPickupItem* NewItem = GetWorld()->SpawnActor<ATDPickupItem>(LootClass, GetActorLocation(), FRotator::ZeroRotator, SpawnParams);

	if (NewItem)
	{
		// После исправления доступа (Вариант 1 или 2) ошибка исчезнет:
		NewItem->Amount = AmmoAmountToDrop;
	}
}

void ATDTargetDummy::HandleDeath()
{
	if (HasAuthority())
	{
		SpawnLoot();
		Destroy();
	}
}