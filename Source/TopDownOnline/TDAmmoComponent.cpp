#include "TDAmmoComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/Engine.h" // Для GEngine

UTDAmmoComponent::UTDAmmoComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UTDAmmoComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority())
	{
		AddAmmo(EAmmoType::EAT_Pistol, 30);
		AddAmmo(EAmmoType::EAT_Rifle, 60);
	}
}

void UTDAmmoComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UTDAmmoComponent, CurrentClipAmmo);
	DOREPLIFETIME(UTDAmmoComponent, AmmoInventory);
	DOREPLIFETIME(UTDAmmoComponent, bIsReloading);
}

void UTDAmmoComponent::ConsumeAmmo()
{
	if (CurrentClipAmmo > 0) CurrentClipAmmo--;
}

void UTDAmmoComponent::AddAmmo(EAmmoType Type, int32 Amount)
{
	if (!GetOwner()->HasAuthority()) return;

	bool bFound = false;

	// Используем индексный цикл для прямого доступа к памяти массива
	for (int32 i = 0; i < AmmoInventory.Num(); i++)
	{
		if (AmmoInventory[i].AmmoType == Type)
		{
			AmmoInventory[i].Amount += Amount;
			bFound = true;
			break;
		}
	}

	if (!bFound)
	{
		FAmmoInventoryItem NewItem;
		NewItem.AmmoType = Type;
		NewItem.Amount = Amount;
		AmmoInventory.Add(NewItem);
	}

	// ОТЛАДКА: Сообщение на сервере
	if (GEngine)
	{
		FString Msg = FString::Printf(TEXT("SERVER: Added %d ammo. Type: %d"), Amount, (int32)Type);
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, Msg);
	}
}

// Эта функция вызывается ТОЛЬКО на КЛИЕНТЕ, когда сервер прислал новый инвентарь
void UTDAmmoComponent::OnRep_AmmoInventory()
{
	if (GEngine)
	{
		// Проходимся и считаем общее количество, чтобы вывести на экран
		int32 Total = 0;
		for (const auto& Item : AmmoInventory) Total += Item.Amount;

		FString Msg = FString::Printf(TEXT("CLIENT: Ammo Updated! Total in bags: %d"), Total);
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, Msg);
	}
}

int32 UTDAmmoComponent::GetAmmoAmount(EAmmoType Type) const
{
	for (const FAmmoInventoryItem& Item : AmmoInventory)
	{
		if (Item.AmmoType == Type) return Item.Amount;
	}
	return 0;
}

bool UTDAmmoComponent::CanReload(EAmmoType Type, int32 MaxClip)
{
	return !bIsReloading && CurrentClipAmmo < MaxClip && GetAmmoAmount(Type) > 0;
}

void UTDAmmoComponent::StartReload(float ReloadTime, EAmmoType Type, int32 MaxClip)
{
	bIsReloading = true;
	FTimerDelegate ReloadDelegate;
	ReloadDelegate.BindUFunction(this, FName("FinishReload"), Type, MaxClip);
	GetWorld()->GetTimerManager().SetTimer(ReloadTimerHandle, ReloadDelegate, ReloadTime, false);
}

void UTDAmmoComponent::FinishReload(EAmmoType Type, int32 MaxClip)
{
	if (!GetOwner()->HasAuthority()) return;

	bIsReloading = false;
	int32 NeededAmmo = MaxClip - CurrentClipAmmo;

	// Используем индекс, чтобы гарантировать изменение структуры
	for (int32 i = 0; i < AmmoInventory.Num(); i++)
	{
		if (AmmoInventory[i].AmmoType == Type)
		{
			int32 Available = AmmoInventory[i].Amount;
			int32 AmountToTake = FMath::Min(NeededAmmo, Available);
			CurrentClipAmmo += AmountToTake;
			AmmoInventory[i].Amount -= AmountToTake;

			// Принудительно вызываем OnRep на сервере (опционально, если нужно обновление UI сервера)
			// Но для Listen Server это полезно
			if (GetOwner()->GetNetMode() == NM_ListenServer)
			{
				OnRep_AmmoInventory();
			}
			break;
		}
	}
}