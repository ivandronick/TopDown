#include "TDInventoryComponent.h"
#include "TDItemData.h"
#include "Net/UnrealNetwork.h"

UTDInventoryComponent::UTDInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UTDInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		InitializeInventory();
	}
}

void UTDInventoryComponent::InitializeInventory()
{
	MainInventory.SetNum(30);
	WeaponSlots.SetNum(3);
}

void UTDInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UTDInventoryComponent, MainInventory);
	DOREPLIFETIME(UTDInventoryComponent, WeaponSlots);
}

void UTDInventoryComponent::OnRep_Inventory()
{
	OnInventoryUpdated.Broadcast();
}

bool UTDInventoryComponent::AddItem(UTDItemData* Data, int32 Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !Data) return false;

    int32 AmountRemaining = Amount;

    // 1. Пытаемся добавить в существующие стаки
    if (Data->MaxStackSize > 1)
    {
        for (FInventorySlot& Slot : MainInventory)
        {
            if (Slot.ItemData == Data && Slot.Quantity < Data->MaxStackSize)
            {
                int32 CanAdd = Data->MaxStackSize - Slot.Quantity;
                int32 ToAdd = FMath::Min(AmountRemaining, CanAdd);

                Slot.Quantity += ToAdd;
                AmountRemaining -= ToAdd;

                if (AmountRemaining <= 0)
                {
                    OnRep_Inventory();
                    return true;
                }
            }
        }
    }

    // 2. Если всё еще остались предметы, ищем новые пустые ячейки
    while (AmountRemaining > 0)
    {
        bool bFoundEmpty = false;
        for (FInventorySlot& Slot : MainInventory)
        {
            if (Slot.IsEmpty())
            {
                int32 ToAdd = FMath::Min(AmountRemaining, Data->MaxStackSize);
                Slot.ItemData = Data;
                Slot.Quantity = ToAdd;
                AmountRemaining -= ToAdd;
                bFoundEmpty = true;
                break; // Выходим из внутреннего цикла, чтобы проверить AmountRemaining
            }
        }

        if (!bFoundEmpty) break; // Инвентарь забит
    }

    OnRep_Inventory();
    return AmountRemaining == 0; // Вернем true, если всё удалось разложить
}

void UTDInventoryComponent::Server_MoveItem_Implementation(int32 FromIndex, bool bFromWeaponSlot, int32 ToIndex, bool bToWeaponSlot)
{
	TArray<FInventorySlot>& FromArray = bFromWeaponSlot ? WeaponSlots : MainInventory;
	TArray<FInventorySlot>& ToArray = bToWeaponSlot ? WeaponSlots : MainInventory;

	if (!FromArray.IsValidIndex(FromIndex) || !ToArray.IsValidIndex(ToIndex)) return;

	// Валидация оружия
	if (bToWeaponSlot && FromArray[FromIndex].ItemData && FromArray[FromIndex].ItemData->ItemType != EItemType::EIT_Weapon) return;

	FInventorySlot Temp = ToArray[ToIndex];
	ToArray[ToIndex] = FromArray[FromIndex];
	FromArray[FromIndex] = Temp;

	OnRep_Inventory();
}