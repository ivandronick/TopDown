#include "TDInventorySlotWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "TDItemData.h"

void UTDInventorySlotWidget::RefreshSlot_Implementation(FInventorySlot SlotData)
{
	// Проверяем, есть ли данные о предмете в слоте
	if (SlotData.ItemData)
	{
		// Устанавливаем иконку предмета из Data Asset
		if (ItemIcon)
		{
			ItemIcon->SetVisibility(ESlateVisibility::Visible);
			ItemIcon->SetBrushFromTexture(SlotData.ItemData->ItemIcon);
		}

		// Логика отображения количества предметов (стака)
		if (QuantityText)
		{
			if (SlotData.Quantity > 1)
			{
				QuantityText->SetVisibility(ESlateVisibility::Visible);
				QuantityText->SetText(FText::AsNumber(SlotData.Quantity));
			}
			else
			{
				// Если предмет один, скрываем текст с цифрой
				QuantityText->SetVisibility(ESlateVisibility::Hidden);
			}
		}
	}
	else
	{
		// Если слот пустой, скрываем иконку и текст
		if (ItemIcon)
		{
			ItemIcon->SetVisibility(ESlateVisibility::Hidden);
		}

		if (QuantityText)
		{
			QuantityText->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}