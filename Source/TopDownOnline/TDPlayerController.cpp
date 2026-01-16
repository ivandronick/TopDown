#include "TDPlayerController.h"
#include "TDCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetMathLibrary.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"

void ATDPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// Показываем курсор
	bShowMouseCursor = true;

	// Устанавливаем тип Default. 
	CurrentMouseCursor = EMouseCursor::Default;

	// Настройка фокуса, чтобы первый клик не "проглатывался" системой
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	InputMode.SetHideCursorDuringCapture(false);

	// Это заставит игру сразу захватить мышь
	SetInputMode(InputMode);

	if (IsLocalController() && HUDWidgetClass)
	{
		HUDWidgetPtr = CreateWidget<UUserWidget>(GetWorld(), HUDWidgetClass);
		if (HUDWidgetPtr)
		{
			HUDWidgetPtr->AddToViewport();
		}
	}
}

void ATDPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputComponent->BindAxis("MoveForward", this, &ATDPlayerController::MoveForward);
	InputComponent->BindAxis("MoveRight", this, &ATDPlayerController::MoveRight);

	InputComponent->BindAction("Jump", IE_Pressed, this, &ATDPlayerController::JumpPressed);
	InputComponent->BindAction("Jump", IE_Released, this, &ATDPlayerController::JumpReleased);

	InputComponent->BindAction("Dash", IE_Pressed, this, &ATDPlayerController::DashPressed);

	InputComponent->BindAxis("MouseWheel", this, &ATDPlayerController::ZoomCamera);

	InputComponent->BindAction("Fire", IE_Pressed, this, &ATDPlayerController::OnFirePressed);
	InputComponent->BindAction("Reload", IE_Pressed, this, &ATDPlayerController::OnReloadPressed);

	InputComponent->BindAction("ToggleInventory", IE_Pressed, this, &ATDPlayerController::ToggleInventory);
	InputComponent->BindAction("Weapon1", IE_Pressed, this, &ATDPlayerController::EquipWeapon1);
	InputComponent->BindAction("Weapon2", IE_Pressed, this, &ATDPlayerController::EquipWeapon2);
	InputComponent->BindAction("Weapon3", IE_Pressed, this, &ATDPlayerController::EquipWeapon3);
}

void ATDPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// УБИРАЕМ вращение к мышке
	// UpdateRotationToMouse();

	ATDCharacter* TDCharacter = Cast<ATDCharacter>(GetPawn());
	if (!TDCharacter) return;

	USpringArmComponent* Arm = TDCharacter->FindComponentByClass<USpringArmComponent>();
	if (!Arm) return;

	Arm->TargetArmLength = FMath::FInterpTo(
		Arm->TargetArmLength,
		TargetZoomLength,
		DeltaTime,
		6.f
	);
}

void ATDPlayerController::MoveForward(float Value)
{
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn || Value == 0.f) return;

	ControlledPawn->AddMovementInput(FVector::ForwardVector, Value);
}

void ATDPlayerController::MoveRight(float Value)
{
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn || Value == 0.f) return;

	ControlledPawn->AddMovementInput(FVector::RightVector, Value);
}

void ATDPlayerController::JumpPressed()
{
	ATDCharacter* TDCharacter = Cast<ATDCharacter>(GetPawn());
	if (TDCharacter) TDCharacter->Jump();
}

void ATDPlayerController::JumpReleased()
{
	ATDCharacter* TDCharacter = Cast<ATDCharacter>(GetPawn());
	if (TDCharacter) TDCharacter->StopJumping();
}

void ATDPlayerController::DashPressed()
{
	ATDCharacter* TDChar = Cast<ATDCharacter>(GetPawn());
	if (TDChar)
	{
		TDChar->Dash();
	}
}

void ATDPlayerController::ZoomCamera(float Value)
{
	if (Value == 0.f) return;

	TargetZoomLength -= Value * 120.f;
	TargetZoomLength = FMath::Clamp(TargetZoomLength, MinZoom, MaxZoom);
}

void ATDPlayerController::OnFirePressed()
{
	// БЛОКИРОВКА СТРЕЛЬБЫ: если инвентарь открыт, выходим
	if (bInventoryOpen) return;

	if (ATDCharacter* TargetPawn = Cast<ATDCharacter>(GetPawn()))
	{
		TargetPawn->StartFire();
	}
}

void ATDPlayerController::OnReloadPressed()
{
	if (ATDCharacter* TargetPawn = Cast<ATDCharacter>(GetPawn()))
	{
		TargetPawn->StartReload();
	}
}

void ATDPlayerController::ToggleInventory()
{
	if (!InventoryWidgetClass) return;

	if (!bInventoryOpen)
	{
		if (!InventoryWidgetPtr)
		{
			InventoryWidgetPtr = CreateWidget<UUserWidget>(this, InventoryWidgetClass);
		}

		if (InventoryWidgetPtr)
		{
			InventoryWidgetPtr->AddToViewport();
			bInventoryOpen = true;

			FInputModeGameAndUI InputMode;
			InputMode.SetWidgetToFocus(InventoryWidgetPtr->TakeWidget());

			// ПРЕПЯТСТВУЕМ ИСЧЕЗНОВЕНИЮ:
			InputMode.SetHideCursorDuringCapture(false);
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

			SetInputMode(InputMode);

			// Принудительно ставим курсор в состояние Default (или Hand, если настроено)
			bShowMouseCursor = true;
			CurrentMouseCursor = EMouseCursor::Hand;
		}
	}
	else
	{
		if (InventoryWidgetPtr)
		{
			InventoryWidgetPtr->RemoveFromParent();
			bInventoryOpen = false;

			// 1. Сначала возвращаем режим игры
			FInputModeGameOnly InputMode;
			// Позволяет мыши не «залипать» при первом клике после UI
			InputMode.SetConsumeCaptureMouseDown(false);
			SetInputMode(InputMode);

			// 2. ЯВНО возвращаем фокус во вьюпорт
			FSlateApplication::Get().SetAllUserFocusToGameViewport();

			bShowMouseCursor = true;
			// Сбрасываем курсор на стандартный, если в UI был Hand
			CurrentMouseCursor = EMouseCursor::Default;
		}
	}
}

// Заглушки для смены оружия (логику напишем на этапе 4)
void ATDPlayerController::EquipWeapon1() { /* Логика выбора слота 0 */ }
void ATDPlayerController::EquipWeapon2() { /* Логика выбора слота 1 */ }
void ATDPlayerController::EquipWeapon3() { /* Логика выбора слота 2 */ }