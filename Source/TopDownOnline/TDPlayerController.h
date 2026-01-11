#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TDPlayerController.generated.h"

UCLASS()
class TOPDOWNONLINE_API ATDPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void PlayerTick(float DeltaTime) override;

	// Функция для открытия/закрытия инвентаря
	void ToggleInventory();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void JumpPressed();
	void JumpReleased();
	void DashPressed();
	void ZoomCamera(float Value);
	void OnFirePressed();
	void OnReloadPressed();

	// Функции для смены оружия (1, 2, 3)
	void EquipWeapon1();
	void EquipWeapon2();
	void EquipWeapon3();

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<class UUserWidget> HUDWidgetClass;

	UPROPERTY()
	class UUserWidget* HUDWidgetPtr;

	// Класс виджета инвентаря
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<class UUserWidget> InventoryWidgetClass;

	UPROPERTY()
	class UUserWidget* InventoryWidgetPtr;

private:
	float TargetZoomLength = 900.f;
	bool bInventoryOpen = false;

	const float MinZoom = 600.f;
	const float MaxZoom = 1200.f;
};