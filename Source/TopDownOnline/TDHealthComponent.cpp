#include "TDHealthComponent.h"
#include "Net/UnrealNetwork.h"

UTDHealthComponent::UTDHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true); // Включаем репликацию компонента
	Health = MaxHealth;
}

void UTDHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	// Подписываемся на стандартную систему урона Unreal Engine
	// Важно: урон обрабатывается только на СЕРВЕРЕ
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		Health = MaxHealth;
		GetOwner()->OnTakePointDamage.AddDynamic(this, &UTDHealthComponent::HandleTakePointDamage);
	}
}

void UTDHealthComponent::HandleTakePointDamage(AActor* DamagedActor, float Damage, AController* InstigatedBy, FVector HitLocation, UPrimitiveComponent* FHitComponent, FName BoneName, FVector ShotFromDirection, const UDamageType* DamageType, AActor* DamageCauser)
{
	if (Damage <= 0.f || Health <= 0.f) return;

	// Уменьшаем здоровье (только на сервере)
	Health = FMath::Clamp(Health - Damage, 0.f, MaxHealth);

	// Вызываем событие обновления на сервере (для серверных ботов)
	OnHealthChanged.Broadcast(Health, MaxHealth);

	if (Health <= 0.f)
	{
		OnDeath.Broadcast();
	}
}

void UTDHealthComponent::OnRep_Health(float OldHealth)
{
	// Вызывается на клиентах, когда сервер прислал новое значение Health
	OnHealthChanged.Broadcast(Health, MaxHealth);

	if (Health <= 0.f)
	{
		OnDeath.Broadcast();
	}
}

void UTDHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UTDHealthComponent, Health); // Реплицируем только текущее здоровье
}