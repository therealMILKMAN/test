#include "OffeneWeiteHUD.h"
#include "OffeneWeiteGameMode.h"
#include "OffeneWeiteTractor.h"
#include "OffeneWeitePlayerCharacter.h"
#include "OffeneWeiteSoilField.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/InputSettings.h"
#include "InputCoreTypes.h"

namespace
{
struct FMenuBinding
{
	const TCHAR* Section;
	const TCHAR* Label;
	FName MappingName;
	bool bAxis;
	float Scale;
	FKey DefaultKey;
};

const TArray<FMenuBinding>& GetMenuBindings()
{
	static const TArray<FMenuBinding> Bindings = {
		{ TEXT("ZU FUSS"), TEXT("Vorwärts laufen"), TEXT("WalkForward"), true, 1.f, EKeys::W },
		{ TEXT("ZU FUSS"), TEXT("Rückwärts laufen"), TEXT("WalkForward"), true, -1.f, EKeys::S },
		{ TEXT("ZU FUSS"), TEXT("Nach links laufen"), TEXT("WalkRight"), true, -1.f, EKeys::A },
		{ TEXT("ZU FUSS"), TEXT("Nach rechts laufen"), TEXT("WalkRight"), true, 1.f, EKeys::D },
		{ TEXT("ZU FUSS"), TEXT("Sprinten"), TEXT("Sprint"), false, 0.f, EKeys::F },
		{ TEXT("ZU FUSS"), TEXT("Springen"), TEXT("Jump"), false, 0.f, EKeys::SpaceBar },
		{ TEXT("ZU FUSS"), TEXT("Traktor einsteigen"), TEXT("EnterVehicle"), false, 0.f, EKeys::E },
		{ TEXT("ALLGEMEIN"), TEXT("Menü öffnen / schließen"), TEXT("MenuToggle"), false, 0.f, EKeys::P },
		{ TEXT("ALLGEMEIN"), TEXT("Bodenkarte öffnen / schließen"), TEXT("MapToggle"), false, 0.f, EKeys::M },
		{ TEXT("ALLGEMEIN"), TEXT("Zeit langsamer / Pause"), TEXT("TimeSlower"), false, 0.f, EKeys::Nine },
		{ TEXT("ALLGEMEIN"), TEXT("Zeit schneller"), TEXT("TimeFaster"), false, 0.f, EKeys::Zero },
		{ TEXT("ZU FUSS"), TEXT("Nächsten Traktor betreten"), TEXT("SwitchVehicle"), false, 0.f, EKeys::Tab },
		{ TEXT("TRAKTOR"), TEXT("Gas"), TEXT("Throttle"), true, 1.f, EKeys::W },
		{ TEXT("TRAKTOR"), TEXT("Bremsen"), TEXT("Throttle"), true, -1.f, EKeys::S },
		{ TEXT("TRAKTOR"), TEXT("Lenken links"), TEXT("Steering"), true, -1.f, EKeys::A },
		{ TEXT("TRAKTOR"), TEXT("Lenken rechts"), TEXT("Steering"), true, 1.f, EKeys::D },
		{ TEXT("TRAKTOR"), TEXT("Fahrtrichtung wechseln"), TEXT("Direction"), false, 0.f, EKeys::SpaceBar },
		{ TEXT("TRAKTOR"), TEXT("Motor starten / stoppen"), TEXT("Engine"), false, 0.f, EKeys::Enter },
		{ TEXT("TRAKTOR"), TEXT("Aussteigen"), TEXT("ExitVehicle"), false, 0.f, EKeys::E },
		{ TEXT("TRAKTOR"), TEXT("Maschine an-/abkuppeln"), TEXT("Machine"), false, 0.f, EKeys::Q },
		{ TEXT("TRAKTOR"), TEXT("Maschine heben / senken"), TEXT("MachineHeight"), false, 0.f, EKeys::V },
		{ TEXT("TRAKTOR"), TEXT("Sämaschine ein/aus"), TEXT("SeederToggle"), false, 0.f, EKeys::B },
		{ TEXT("TRAKTOR"), TEXT("Fahrzeug wechseln"), TEXT("SwitchVehicle"), false, 0.f, EKeys::Tab }
	};
	return Bindings;
}

FString GetTimeSpeedLabel(int32 Index)
{
 static const TCHAR* Labels[] = { TEXT("PAUSE"), TEXT("x1"), TEXT("x2"), TEXT("x10"), TEXT("x500"), TEXT("x1000"), TEXT("x2000") };
	return Labels[FMath::Clamp(Index, 0, 6)];
}

FString GetCalendarMonthName(int32 Month)
{
	static const TCHAR* Names[] = { TEXT("Januar"), TEXT("Februar"), TEXT("März"), TEXT("April"), TEXT("Mai"), TEXT("Juni"), TEXT("Juli"), TEXT("August"), TEXT("September"), TEXT("Oktober"), TEXT("November"), TEXT("Dezember") };
	return Names[FMath::Clamp(Month - 1, 0, 11)];
}

FKey GetMappedKey(const FMenuBinding& Binding)
{
	UInputSettings* Settings = UInputSettings::GetInputSettings();
	if (!Settings) return Binding.DefaultKey;
	if (Binding.bAxis)
	{
		TArray<FInputAxisKeyMapping> Mappings;
		Settings->GetAxisMappingByName(Binding.MappingName, Mappings);
		for (const FInputAxisKeyMapping& Mapping : Mappings)
			if (FMath::IsNearlyEqual(Mapping.Scale, Binding.Scale)) return Mapping.Key;
	}
	else
	{
		TArray<FInputActionKeyMapping> Mappings;
		Settings->GetActionMappingByName(Binding.MappingName, Mappings);
		if (Mappings.Num() > 0) return Mappings[0].Key;
	}
	return Binding.DefaultKey;
}
}

void AOffeneWeiteHUD::BeginPlay()
{
	Super::BeginPlay();
	if (APlayerController* PC = GetOwningPlayerController())
	{
		EnableInput(PC);
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
		if (InputComponent)
		{
			InputComponent->BindAction(TEXT("MenuClick"), IE_Pressed, this, &AOffeneWeiteHUD::HandleMenuClick);
			InputComponent->BindAction(TEXT("MenuToggle"), IE_Pressed, this, &AOffeneWeiteHUD::HandleMenuToggle);
			InputComponent->BindAction(TEXT("MapToggle"), IE_Pressed, this, &AOffeneWeiteHUD::HandleMapToggle);
			InputComponent->BindAction(TEXT("TimeSlower"), IE_Pressed, this, &AOffeneWeiteHUD::HandleTimeSlower);
			InputComponent->BindAction(TEXT("TimeFaster"), IE_Pressed, this, &AOffeneWeiteHUD::HandleTimeFaster);
			FInputActionBinding& EnterVehicleBinding = InputComponent->BindAction(TEXT("EnterVehicle"), IE_Pressed, this, &AOffeneWeiteHUD::HandleEnterVehicle);
			EnterVehicleBinding.bConsumeInput = true;
			FInputKeyBinding AnyKeyBinding(FInputChord(EKeys::AnyKey), IE_Pressed);
			AnyKeyBinding.KeyDelegate.BindDelegate(this, &AOffeneWeiteHUD::HandleCapturedKey);
			AnyKeyBinding.bConsumeInput = false;
			InputComponent->KeyBindings.Emplace(MoveTemp(AnyKeyBinding));
		}
	}
}

void AOffeneWeiteHUD::HandleEnterVehicle()
{
	if (bWaitingForBinding || bMapOpen) return;
	APlayerController* PC = GetOwningPlayerController();
	if (!PC) return;
	if (AOffeneWeiteTractor* Tractor = Cast<AOffeneWeiteTractor>(PC->GetPawn()))
	{
		Tractor->RequestExitVehicle();
		return;
	}
	if (AOffeneWeitePlayerCharacter* Player = Cast<AOffeneWeitePlayerCharacter>(PC->GetPawn()))
		Player->EnterTractor();
}

void AOffeneWeiteHUD::HandleMenuToggle()
{
	if (bWaitingForBinding) return;
	if (bMapOpen) { HandleMapToggle(); return; }
	if (AOffeneWeiteGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>() : nullptr) Mode->ToggleMenu();
}

void AOffeneWeiteHUD::HandleMapToggle()
{
	if (bWaitingForBinding) return;
	AOffeneWeiteGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>() : nullptr;
	if (!Mode || Mode->IsMainMenuOpen() || !Mode->IsWorldStarted()) return;
	bMapOpen = !bMapOpen;
	if (APlayerController* PC = GetOwningPlayerController())
	{
		const bool bDrivingTractor = Cast<AOffeneWeiteTractor>(PC->GetPawn()) != nullptr;
		PC->bShowMouseCursor = bMapOpen || !bDrivingTractor;
		PC->SetIgnoreMoveInput(bMapOpen);
		PC->SetIgnoreLookInput(bMapOpen);
	}
}

void AOffeneWeiteHUD::HandleTimeSlower()
{
	if (bWaitingForBinding || bMapOpen) return;
	if (AOffeneWeiteGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>() : nullptr)
		if (Mode->IsWorldStarted() && !Mode->IsMainMenuOpen()) Mode->AdjustTimeSpeed(-1);
}

void AOffeneWeiteHUD::HandleTimeFaster()
{
	if (bWaitingForBinding || bMapOpen) return;
	if (AOffeneWeiteGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>() : nullptr)
		if (Mode->IsWorldStarted() && !Mode->IsMainMenuOpen()) Mode->AdjustTimeSpeed(1);
}

void AOffeneWeiteHUD::ZoomFieldMap(float Direction)
{
	MapMetersVisible = FMath::Clamp(MapMetersVisible * (Direction < 0.f ? .5f : 2.f), 250.f, 4000.f);
}

void AOffeneWeiteHUD::HandleCapturedKey(FKey Key)
{
	if (!bWaitingForBinding || !GetMenuBindings().IsValidIndex(PendingBindingIndex)) return;
	if (Key == EKeys::BackSpace)
	{
		bWaitingForBinding = false;
		PendingBindingIndex = INDEX_NONE;
		if (InputComponent && InputComponent->KeyBindings.Num() > 0) InputComponent->KeyBindings.Last().bConsumeInput = false;
		return;
	}
	if (Key == EKeys::LeftMouseButton || Key == EKeys::RightMouseButton || Key == EKeys::AnyKey) return;
	const FMenuBinding& Binding = GetMenuBindings()[PendingBindingIndex];
	const FKey OldKey = GetMappedKey(Binding);
	if (OldKey != Key)
	{
		if (UInputSettings* Settings = UInputSettings::GetInputSettings())
		{
			if (Binding.bAxis)
			{
				const FInputAxisKeyMapping OldMapping(Binding.MappingName, OldKey, Binding.Scale);
				const FInputAxisKeyMapping NewMapping(Binding.MappingName, Key, Binding.Scale);
				Settings->AddAxisMapping(NewMapping, false);
				Settings->RemoveAxisMapping(OldMapping, false);
			}
			else
			{
				const FInputActionKeyMapping OldMapping(Binding.MappingName, OldKey);
				const FInputActionKeyMapping NewMapping(Binding.MappingName, Key);
				Settings->AddActionMapping(NewMapping, false);
				Settings->RemoveActionMapping(OldMapping, false);
			}
			Settings->SaveKeyMappings();
			Settings->ForceRebuildKeymaps();
		}
	}
	bWaitingForBinding = false;
	PendingBindingIndex = INDEX_NONE;
	if (InputComponent && InputComponent->KeyBindings.Num() > 0) InputComponent->KeyBindings.Last().bConsumeInput = false;
}

void AOffeneWeiteHUD::HandleMenuClick()
{
	APlayerController* PC = GetOwningPlayerController();
	AOffeneWeiteGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>() : nullptr;
	if (PC && Mode && Mode->IsWorldStarted() && !Mode->IsMainMenuOpen() && !bWaitingForBinding && !bMapOpen)
	{
		int32 ViewWidth = 0, ViewHeight = 0;
		float MouseX = 0.f, MouseY = 0.f;
		PC->GetViewportSize(ViewWidth, ViewHeight);
		if (PC->GetMousePosition(MouseX, MouseY))
		{
			const float PanelX = ViewWidth - 270.f;
			const float PanelY = 24.f;
			const float CropPanelX = PanelX - 220.f;
			if (MouseX >= PanelX + 190.f && MouseX <= PanelX + 220.f && MouseY >= PanelY + 5.f && MouseY <= PanelY + 34.f)
			{
				Mode->AdjustTimeSpeed(-1);
				return;
			}
			if (MouseX >= PanelX + 225.f && MouseX <= PanelX + 255.f && MouseY >= PanelY + 5.f && MouseY <= PanelY + 34.f)
			{
				Mode->AdjustTimeSpeed(1);
				return;
			}
			if (MouseX >= CropPanelX + 70.f && MouseX <= CropPanelX + 100.f && MouseY >= PanelY + 5.f && MouseY <= PanelY + 34.f)
			{
				Mode->AdjustCropSimulationDay(-1);
				return;
			}
			if (MouseX >= CropPanelX + 105.f && MouseX <= CropPanelX + 135.f && MouseY >= PanelY + 5.f && MouseY <= PanelY + 34.f)
			{
				Mode->AdjustCropSimulationDay(1);
				return;
			}
		}
	}
	if (bMapOpen)
	{
		if (!PC) return;
		int32 ViewWidth = 0, ViewHeight = 0;
		float MouseX = 0.f, MouseY = 0.f;
		PC->GetViewportSize(ViewWidth, ViewHeight);
		if (!PC->GetMousePosition(MouseX, MouseY)) return;
		const float Side = FMath::Min(ViewWidth - 120.f, ViewHeight - 170.f);
		const float MapSize = FMath::Max(240.f, Side);
		const float MapX = (ViewWidth - MapSize) * .5f;
		const float MapY = (ViewHeight - MapSize) * .5f;
		const float ButtonsY = MapY - 48.f;
		if (MouseY >= ButtonsY && MouseY <= ButtonsY + 38.f)
		{
		if (MouseX >= MapX + MapSize - 88.f && MouseX <= MapX + MapSize - 48.f) ZoomFieldMap(1.f);
		else if (MouseX >= MapX + MapSize - 42.f && MouseX <= MapX + MapSize - 2.f) ZoomFieldMap(-1.f);
		}
		return;
	}
	if (!Mode || !Mode->IsMainMenuOpen() || !PC) return;
	if (bWaitingForBinding) return;
	if (bKeyBindingsOpen)
	{
		int32 ViewWidth = 0, ViewHeight = 0;
		PC->GetViewportSize(ViewWidth, ViewHeight);
		float MouseX = 0.f, MouseY = 0.f;
		if (!PC->GetMousePosition(MouseX, MouseY)) return;
		constexpr float PanelX = 32.f;
		if (MouseY >= ViewHeight - 78.f && MouseX >= PanelX && MouseX <= PanelX + 280.f)
		{
			bKeyBindingsOpen = false;
			bBindingsSecondPage = false;
			return;
		}
		if (MouseY >= ViewHeight - 78.f && MouseX >= PanelX + 310.f && MouseX <= PanelX + 620.f)
		{
			bBindingsSecondPage = !bBindingsSecondPage;
			return;
		}
		if (MouseY >= ViewHeight - 132.f && MouseY <= ViewHeight - 92.f && MouseX >= PanelX + 390.f && MouseX <= PanelX + 690.f)
		{
			Mode->SetCameraSensitivity(.2f + 2.8f * FMath::Clamp((MouseX - (PanelX + 390.f)) / 300.f, 0.f, 1.f));
			return;
		}
		const float StartY = 150.f, RowHeight = 36.f;
		int32 Row = 0;
		for (int32 Index = 0; Index < GetMenuBindings().Num(); ++Index)
		{
			const FMenuBinding& Binding = GetMenuBindings()[Index];
			const bool bTractorBinding = FCString::Strcmp(Binding.Section, TEXT("TRAKTOR")) == 0;
			if (bTractorBinding != bBindingsSecondPage) continue;
			const float X = PanelX + 18.f;
			const float Y = StartY + Row++ * RowHeight;
			if (MouseX >= X && MouseX <= X + 680.f && MouseY >= Y && MouseY <= Y + 34.f)
			{
				PendingBindingIndex = Index;
				bWaitingForBinding = true;
				if (InputComponent && InputComponent->KeyBindings.Num() > 0) InputComponent->KeyBindings.Last().bConsumeInput = true;
				return;
			}
		}
		return;
	}
	float MouseX = 0.f, MouseY = 0.f;
	int32 ViewWidth = 0, ViewHeight = 0;
	if (!PC->GetMousePosition(MouseX, MouseY)) return;
	PC->GetViewportSize(ViewWidth, ViewHeight);
	const float CenterX = ViewWidth * .5f, Top = ViewHeight * .36f;
	const float ButtonX = CenterX - 220.f, ButtonWidth = 440.f;
	auto Hit = [MouseX, MouseY, ButtonX, ButtonWidth](float Y)
	{
		return MouseX >= ButtonX && MouseX <= ButtonX + ButtonWidth && MouseY >= Y && MouseY <= Y + 50.f;
	};
	if (Hit(Top)) { if (Mode->IsWorldStarted()) Mode->ContinueGame(); else Mode->StartNewGame(); }
	else if (Hit(Top + 62.f)) Mode->LoadSavedGame();
	else if (Hit(Top + 124.f)) Mode->SaveCurrentGame();
	else if (MouseY >= Top + 213.f && MouseY <= Top + 253.f)
	{
		const float VolumeX = CenterX - 150.f;
		if (MouseX < VolumeX) Mode->AdjustMasterVolume(-.1f);
		else if (MouseX > VolumeX + 300.f) Mode->AdjustMasterVolume(.1f);
		else Mode->SetMasterVolume((MouseX - VolumeX) / 300.f);
	}
	else if (Hit(Top + 285.f)) Mode->ToggleWindowMode();
	else if (Hit(Top + 345.f)) { bKeyBindingsOpen = true; bBindingsSecondPage = false; }
	else if (Hit(Top + 405.f)) Mode->QuitGame();
}

void AOffeneWeiteHUD::DrawKeyBindingsMenu()
{
	auto DrawRect = [this](float X, float Y, float W, float H, FLinearColor Color)
	{
		FCanvasTileItem Item(FVector2D(X, Y), FVector2D(W, H), Color);
		Canvas->DrawItem(Item);
	};
	const float PanelX = 32.f;
	DrawRect(0.f, 0.f, Canvas->ClipX, Canvas->ClipY, FLinearColor(.015f, .035f, .03f, .84f));
	DrawRect(PanelX, 24.f, 1080.f, Canvas->ClipY - 48.f, FLinearColor(.06f, .12f, .09f, .98f));
	Canvas->SetDrawColor(235, 241, 221, 255);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("TASTENBELEGUNG"), PanelX + 24.f, 34.f, 1.8f, 1.8f);
	Canvas->SetDrawColor(187, 203, 173, 255);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("Aktion anklicken und neue Taste drücken. RÜCKTASTE bricht ab."), PanelX + 24.f, 78.f);
	Canvas->SetDrawColor(219, 230, 205, 255);
	Canvas->DrawText(GEngine->GetSmallFont(), bBindingsSecondPage ? TEXT("SEITE 2 · TRAKTOR") : TEXT("SEITE 1 · ZU FUSS / ALLGEMEIN"), PanelX + 38.f, 118.f, 1.2f, 1.2f);
	int32 Row = 0;
	for (int32 Index = 0; Index < GetMenuBindings().Num(); ++Index)
	{
		const FMenuBinding& Binding = GetMenuBindings()[Index];
		const bool bTractorBinding = FCString::Strcmp(Binding.Section, TEXT("TRAKTOR")) == 0;
		if (bTractorBinding != bBindingsSecondPage) continue;
		const float X = PanelX + 18.f;
		const float Y = 150.f + Row++ * 36.f;
		const bool bPending = bWaitingForBinding && PendingBindingIndex == Index;
		DrawRect(X, Y, 680.f, 34.f, bPending ? FLinearColor(.43f, .34f, .16f, 1.f) : FLinearColor(.13f, .22f, .16f, 1.f));
		Canvas->SetDrawColor(239, 243, 226, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), Binding.Label, X + 12.f, Y + 9.f);
		const FString KeyLabel = bPending ? TEXT("TASTE DRÜCKEN…") : GetMappedKey(Binding).GetDisplayName().ToString();
		Canvas->DrawText(GEngine->GetSmallFont(), KeyLabel, X + 540.f, Y + 9.f);
	}
	if (AOffeneWeiteGameMode* Mode = GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>())
	{
		const float CameraY = Canvas->ClipY - 132.f;
		const float Sensitivity = Mode->GetCameraSensitivity();
		Canvas->SetDrawColor(232, 238, 216, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("KAMERA-EMPFINDLICHKEIT  %.1f"), Sensitivity), PanelX + 390.f, CameraY - 22.f);
		DrawRect(PanelX + 390.f, CameraY, 300.f, 10.f, FLinearColor(.18f, .24f, .18f, 1.f));
		DrawRect(PanelX + 390.f, CameraY, 300.f * (Sensitivity - .2f) / 2.8f, 10.f, FLinearColor(.62f, .75f, .46f, 1.f));
		DrawRect(PanelX + 386.f + 300.f * (Sensitivity - .2f) / 2.8f, CameraY - 5.f, 8.f, 20.f, FLinearColor(.96f, .96f, .85f, 1.f));
	}
	const float BackY = Canvas->ClipY - 78.f;
	DrawRect(PanelX + 18.f, BackY, 280.f, 42.f, FLinearColor(.18f, .30f, .21f, 1.f));
	DrawRect(PanelX + 318.f, BackY, 300.f, 42.f, FLinearColor(.18f, .30f, .21f, 1.f));
	Canvas->SetDrawColor(245, 246, 230, 255);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("ZURÜCK"), PanelX + 123.f, BackY + 13.f, 1.1f, 1.1f);
	Canvas->DrawText(GEngine->GetSmallFont(), bBindingsSecondPage ? TEXT("< SEITE 1") : TEXT("SEITE 2 >"), PanelX + 408.f, BackY + 13.f, 1.1f, 1.1f);
}

void AOffeneWeiteHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GEngine || !GetWorld()) return;
	auto DrawRect = [this](float X, float Y, float W, float H, FLinearColor Color)
	{
		FCanvasTileItem Item(FVector2D(X, Y), FVector2D(W, H), Color);
		Canvas->DrawItem(Item);
	};
	AOffeneWeiteGameMode* Mode = GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>();
	if (Mode && Mode->IsMainMenuOpen())
	{
		if (bKeyBindingsOpen) { DrawKeyBindingsMenu(); return; }
		const float CX = Canvas->ClipX * .5f, Top = Canvas->ClipY * .36f;
		DrawRect(0.f, 0.f, Canvas->ClipX, Canvas->ClipY, FLinearColor(.015f, .035f, .03f, .82f));
		DrawRect(CX - 270.f, Top - 110.f, 540.f, 610.f, FLinearColor(.06f, .12f, .09f, .98f));
		Canvas->SetDrawColor(232, 238, 216, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("OFFENE WEITE"), CX - 145.f, Top - 82.f, 2.1f, 2.1f);
		Canvas->SetDrawColor(175, 192, 163, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("DEIN TRAKTORABENTEUER"), CX - 110.f, Top - 38.f);
		auto Button = [&](float Y, const FString& Label, bool Enabled)
		{
			DrawRect(CX - 220.f, Y, 440.f, 50.f, Enabled ? FLinearColor(.16f, .29f, .20f, 1.f) : FLinearColor(.12f, .16f, .13f, 1.f));
			Canvas->SetDrawColor(Enabled ? 245 : 135, Enabled ? 246 : 145, Enabled ? 229 : 135, 255);
			Canvas->DrawText(GEngine->GetSmallFont(), Label, CX - 82.f, Y + 15.f, 1.15f, 1.15f);
		};
		Button(Top, Mode->IsWorldStarted() ? TEXT("WEITERSPIELEN") : TEXT("SPIEL STARTEN"), true);
		Button(Top + 62.f, TEXT("SPIEL LADEN"), Mode->HasSavedGame());
		Button(Top + 124.f, TEXT("SPIEL SPEICHERN"), Mode->IsWorldStarted());
		Canvas->SetDrawColor(232, 238, 216, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("EINSTELLUNGEN"), CX - 70.f, Top + 190.f, 1.05f, 1.05f);
		const float VX = CX - 150.f, VY = Top + 222.f;
		DrawRect(VX, VY + 10.f, 300.f, 10.f, FLinearColor(.18f, .24f, .18f, 1.f));
		DrawRect(VX, VY + 10.f, 300.f * Mode->GetMasterVolume(), 10.f, FLinearColor(.62f, .75f, .46f, 1.f));
		DrawRect(VX + 300.f * Mode->GetMasterVolume() - 4.f, VY + 5.f, 8.f, 20.f, FLinearColor(.96f, .96f, .85f, 1.f));
		Canvas->SetDrawColor(218, 229, 205, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("−"), CX - 210.f, VY + 8.f, 1.6f, 1.6f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("+"), CX + 170.f, VY + 8.f, 1.6f, 1.6f);
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("LAUTSTÄRKE  %d%%"), FMath::RoundToInt(Mode->GetMasterVolume() * 100.f)), CX - 65.f, VY + 27.f);
		DrawRect(CX - 220.f, Top + 285.f, 440.f, 50.f, FLinearColor(.13f, .22f, .16f, 1.f));
		Canvas->SetDrawColor(235, 240, 220, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), Mode->IsBorderlessFullscreen() ? TEXT("ANZEIGE: RANDLOS VOLLBILD") : TEXT("ANZEIGE: FENSTER"), CX - 122.f, Top + 302.f);
		DrawRect(CX - 220.f, Top + 345.f, 440.f, 46.f, FLinearColor(.13f, .22f, .16f, 1.f));
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("TASTENBELEGUNG"), CX - 75.f, Top + 359.f, 1.f, 1.f);
		DrawRect(CX - 220.f, Top + 405.f, 440.f, 46.f, FLinearColor(.26f, .12f, .10f, 1.f));
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("SPIEL BEENDEN"), CX - 75.f, Top + 419.f, 1.f, 1.f);
		Canvas->SetDrawColor(168, 185, 157, 255);
		const FString MenuKey = GetMappedKey(FMenuBinding{ TEXT("MENÜ"), TEXT("Menü öffnen / schließen"), TEXT("MenuToggle"), false, 0.f, EKeys::P }).GetDisplayName().ToString();
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("Lautstärke anklicken · %s zurück"), *MenuKey), CX - 150.f, Top + 466.f);
		return;
	}
	if (Mode && Mode->IsWorldStarted())
	{
		const float TimePanelX = Canvas->ClipX - 270.f;
		const float TimePanelY = 24.f;
		const float CropPanelX = TimePanelX - 220.f;
		DrawRect(TimePanelX - 60.f, TimePanelY, 320.f, 139.f, FLinearColor(.035f, .055f, .075f, .94f));
		DrawRect(CropPanelX, TimePanelY, 145.f, 40.f, FLinearColor(.035f, .075f, .055f, .94f));
		Canvas->SetDrawColor(70, 145, 255, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("ZEIT  %s"), *GetTimeSpeedLabel(Mode->GetTimeSpeedIndex())), TimePanelX - 48.f, TimePanelY + 10.f, 1.25f, 1.25f);
		Canvas->SetDrawColor(135, 220, 155, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("MAIS"), CropPanelX + 10.f, TimePanelY + 12.f, .85f, .85f);
		DrawRect(CropPanelX + 70.f, TimePanelY + 6.f, 30.f, 28.f, FLinearColor(.12f, .34f, .20f, 1.f));
		DrawRect(CropPanelX + 105.f, TimePanelY + 6.f, 30.f, 28.f, FLinearColor(.12f, .34f, .20f, 1.f));
		DrawRect(TimePanelX + 190.f, TimePanelY + 6.f, 30.f, 28.f, FLinearColor(.12f, .25f, .48f, 1.f));
		DrawRect(TimePanelX + 225.f, TimePanelY + 6.f, 30.f, 28.f, FLinearColor(.12f, .25f, .48f, 1.f));
		Canvas->SetDrawColor(245, 247, 255, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("−"), CropPanelX + 78.f, TimePanelY + 8.f, 1.2f, 1.2f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("+"), CropPanelX + 113.f, TimePanelY + 8.f, 1.2f, 1.2f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("−"), TimePanelX + 198.f, TimePanelY + 8.f, 1.2f, 1.2f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("+"), TimePanelX + 233.f, TimePanelY + 8.f, 1.2f, 1.2f);
		const int32 ClockSeconds = Mode->GetTimeOfDaySeconds();
		const int32 Hour = ClockSeconds / 3600;
		const int32 Minute = (ClockSeconds % 3600) / 60;
		Canvas->SetDrawColor(255, 82, 74, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("%02d:%02d"), Hour, Minute), TimePanelX + 12.f, TimePanelY + 43.f, 1.8f, 1.8f);
		Canvas->SetDrawColor(255, 218, 65, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("%02d.%s.%04d"), Mode->GetCalendarDay(), *GetCalendarMonthName(Mode->GetCalendarMonth()), Mode->GetCalendarYear()), TimePanelX + 110.f, TimePanelY + 70.f, 1.05f, 1.05f);
		Canvas->SetDrawColor(190, 204, 220, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("0 schneller     9 langsamer/Pause"), TimePanelX - 48.f, TimePanelY + 111.f, .9f, .9f);
	}
	if (bMapOpen)
	{
		const float Side = FMath::Min(Canvas->ClipX - 120.f, Canvas->ClipY - 170.f);
		const float MapSize = FMath::Max(240.f, Side);
		const float MapX = (Canvas->ClipX - MapSize) * .5f;
		const float MapY = (Canvas->ClipY - MapSize) * .5f;
		constexpr int32 MapPixels = 160;
		const float CellPixels = MapSize / MapPixels;
		DrawRect(0.f, 0.f, Canvas->ClipX, Canvas->ClipY, FLinearColor(.008f, .015f, .012f, .92f));
		DrawRect(MapX - 10.f, MapY - 10.f, MapSize + 20.f, MapSize + 20.f, FLinearColor(.07f, .10f, .065f, 1.f));
		DrawRect(MapX, MapY, MapSize, MapSize, FLinearColor(.018f, .055f, .009f, 1.f));
		const APawn* Pawn = GetOwningPlayerController() ? GetOwningPlayerController()->GetPawn() : nullptr;
		if (AOffeneWeiteSoilField* SoilField = AOffeneWeiteSoilField::Find(GetWorld()))
		{
			if (Pawn)
			{
				const FVector Center = Pawn->GetActorLocation();
				const float MapExtentCm = MapMetersVisible * 100.f;
				if (MapMetersVisible >= 4000.f)
				{
					constexpr float OverviewCellCm = 2500.f;
					const float MinWorldX = Center.X - MapExtentCm * .5f;
					const float MinWorldY = Center.Y - MapExtentCm * .5f;
					const int32 MinCellX = FMath::FloorToInt(MinWorldX / OverviewCellCm);
					const int32 MaxCellX = FMath::FloorToInt((MinWorldX + MapExtentCm) / OverviewCellCm);
					const int32 MinCellY = FMath::FloorToInt(MinWorldY / OverviewCellCm);
					const int32 MaxCellY = FMath::FloorToInt((MinWorldY + MapExtentCm) / OverviewCellCm);
					for (int32 CellY = MinCellY; CellY <= MaxCellY; ++CellY)
					for (int32 CellX = MinCellX; CellX <= MaxCellX; ++CellX)
					{
						if (!SoilField->IsMapCellCultivated(CellX, CellY)) continue;
						const float Left = MapX + ((CellX * OverviewCellCm - MinWorldX) / MapExtentCm) * MapSize;
						const float Right = MapX + (((CellX + 1) * OverviewCellCm - MinWorldX) / MapExtentCm) * MapSize;
						const float Top = MapY + (1.f - ((CellY + 1) * OverviewCellCm - MinWorldY) / MapExtentCm) * MapSize;
						const float Bottom = MapY + (1.f - (CellY * OverviewCellCm - MinWorldY) / MapExtentCm) * MapSize;
						const float ClippedLeft = FMath::Max(Left, MapX);
						const float ClippedTop = FMath::Max(Top, MapY);
						const float ClippedRight = FMath::Min(Right, MapX + MapSize);
						const float ClippedBottom = FMath::Min(Bottom, MapY + MapSize);
						DrawRect(ClippedLeft, ClippedTop, ClippedRight - ClippedLeft + .2f, ClippedBottom - ClippedTop + .2f, FLinearColor(.48f, .20f, .075f, 1.f));
					}
				}
				else
				{
					const float CmPerPixel = MapExtentCm / MapPixels;
					for (int32 Y = 0; Y < MapPixels; ++Y)
					{
						int32 RunStart = INDEX_NONE;
						for (int32 X = 0; X <= MapPixels; ++X)
						{
							bool bCultivated = false;
							if (X < MapPixels)
							{
								const float WorldX = Center.X + (X + .5f - MapPixels * .5f) * CmPerPixel;
								const float WorldY = Center.Y + (MapPixels * .5f - Y - .5f) * CmPerPixel;
								bCultivated = SoilField->IsCultivatedAtWorldPosition(FVector(WorldX, WorldY, Center.Z));
							}
							if (bCultivated && RunStart == INDEX_NONE) RunStart = X;
							if (!bCultivated && RunStart != INDEX_NONE)
							{
								DrawRect(MapX + RunStart * CellPixels, MapY + Y * CellPixels,
									(X - RunStart) * CellPixels + .2f, CellPixels + .2f, FLinearColor(.48f, .20f, .075f, 1.f));
								RunStart = INDEX_NONE;
							}
						}
					}
				}
				const float SeedCellPixels = MapSize * 100.f / MapExtentCm;
				for (const FIntPoint& SeedCell : SoilField->GetSeededMapCells())
				{
					const float SeedWorldX = (SeedCell.X + .5f) * 100.f;
					const float SeedWorldY = (SeedCell.Y + .5f) * 100.f;
					if (FMath::Abs(SeedWorldX - Center.X) > MapExtentCm * .5f || FMath::Abs(SeedWorldY - Center.Y) > MapExtentCm * .5f) continue;
					const float SeedX = MapX + (SeedWorldX - Center.X + MapExtentCm * .5f) / MapExtentCm * MapSize;
					const float SeedY = MapY + (MapExtentCm * .5f - (SeedWorldY - Center.Y)) / MapExtentCm * MapSize;
				const float MarkerSize = FMath::Clamp(SeedCellPixels + .2f, 1.f, 4.f);
				DrawRect(SeedX - MarkerSize * .5f, SeedY - MarkerSize * .5f, MarkerSize, MarkerSize, FLinearColor(1.f, .48f, .025f, 1.f));
				}
			}
		}
		Canvas->SetDrawColor(242, 240, 218, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("FELDKARTE · %.0f m"), MapMetersVisible), MapX, MapY - 38.f, 1.35f, 1.35f);
		Canvas->SetDrawColor(215, 224, 202, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("Boden und Saat: 100 m sichtbar, weiter weg gespeichert"), MapX, MapY - 17.f);
		const float ButtonsY = MapY - 48.f;
		DrawRect(MapX + MapSize - 88.f, ButtonsY, 40.f, 38.f, FLinearColor(.17f, .30f, .20f, 1.f));
		DrawRect(MapX + MapSize - 42.f, ButtonsY, 40.f, 38.f, FLinearColor(.17f, .30f, .20f, 1.f));
		Canvas->SetDrawColor(245, 245, 225, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("−"), MapX + MapSize - 76.f, ButtonsY + 7.f, 1.5f, 1.5f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("+"), MapX + MapSize - 30.f, ButtonsY + 7.f, 1.5f, 1.5f);
		if (Pawn)
		{
			const float MarkerX = MapX + MapSize * .5f;
			const float MarkerY = MapY + MapSize * .5f;
			DrawRect(MarkerX - 5.f, MarkerY - 5.f, 10.f, 10.f, FLinearColor(.95f, .91f, .55f, 1.f));
		}
		DrawRect(MapX, MapY + MapSize + 14.f, 16.f, 12.f, FLinearColor(.48f, .20f, .075f, 1.f));
		DrawRect(MapX + 218.f, MapY + MapSize + 14.f, 16.f, 12.f, FLinearColor(1.f, .48f, .025f, 1.f));
		Canvas->SetDrawColor(235, 238, 218, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("Dauerhaft bearbeitet"), MapX + 24.f, MapY + MapSize + 10.f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("Gesät (1×1 m)"), MapX + 242.f, MapY + MapSize + 10.f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("M oder P · zurück zum Spiel"), MapX + MapSize - 205.f, MapY + MapSize + 10.f);
		return;
	}

	APawn* CurrentPawn = GetOwningPlayerController() ? GetOwningPlayerController()->GetPawn() : nullptr;
	const AOffeneWeiteTractor* Tractor = Cast<AOffeneWeiteTractor>(CurrentPawn);
	if (!Tractor)
		for (TActorIterator<AOffeneWeiteTractor> It(GetWorld()); It; ++It) { Tractor = *It; break; }
	if (!Tractor || !CurrentPawn) return;
	const bool Driving = CurrentPawn == Tractor;
	const AOffeneWeiteTractor* NearbyTractor = nullptr;
	if (!Driving)
	{
		float NearbyDistance = 450.f;
		for (TActorIterator<AOffeneWeiteTractor> It(GetWorld()); It; ++It)
		{
			const float Distance = It->GetEntryDistance2D(CurrentPawn->GetActorLocation());
			if (Distance <= NearbyDistance) { NearbyDistance = Distance; NearbyTractor = *It; }
		}
	}
	const float PX = Canvas->ClipX - 310.f, PY = Canvas->ClipY - 190.f;
	if (Driving)
	{
		DrawRect(PX, PY, 290.f, 177.f, FLinearColor(.07f, .11f, .08f, .90f));
		Canvas->SetDrawColor(235, 239, 220, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("%03.0f km/h"), Tractor->GetSpeedKmh()), PX + 16.f, PY + 14.f, 1.6f, 1.6f);
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("%d U/min"), Tractor->GetEngineRpm()), PX + 16.f, PY + 56.f, 1.2f, 1.2f);
		const float RX = PX + 16.f, RY = PY + 82.f, RW = 258.f;
		DrawRect(RX, RY, RW / 3.f, 7.f, FLinearColor(.28f, .61f, .34f, 1.f));
		DrawRect(RX + RW / 3.f, RY, RW * 5.f / 12.f, 7.f, FLinearColor(.87f, .69f, .25f, 1.f));
		DrawRect(RX + RW * 3.f / 4.f, RY, RW / 4.f, 7.f, FLinearColor(.76f, .28f, .22f, 1.f));
		DrawRect(RX + RW * Tractor->GetEngineRpm() / 2400.f - 2.f, RY - 3.f, 4.f, 13.f, FLinearColor::White);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("800       1000                      1800"), RX + 50.f, RY + 9.f);
		Canvas->DrawText(GEngine->GetSmallFont(), Tractor->IsEngineRunning() ? TEXT("MOTOR LÄUFT") : TEXT("MOTOR AUS"), PX + 16.f, PY + 111.f);
		Canvas->DrawText(GEngine->GetSmallFont(), Tractor->IsReverseSelected() ? TEXT("R · RÜCKWÄRTS") : TEXT("F · VORWÄRTS"), PX + 16.f, PY + 133.f);
		const bool bSeederTractor = Tractor->GetVehicleIndex() == 1;
		const TCHAR* ImplementName = bSeederTractor ? TEXT("SÄMASCHINE") : TEXT("SCHEIBENEGGE");
		const bool bCanToggleMachine = Tractor->IsMachineAttached()
			|| FVector::Dist2D(Tractor->GetActorLocation(), Tractor->GetMachineMapLocation()) <= 580.f;
		if (bCanToggleMachine)
		{
			const FString MachinePrompt = Tractor->IsMachineAttached()
				? FString::Printf(TEXT("Q: %s ABKUPPELN · V: %s"), ImplementName, Tractor->IsMachineLowered() ? TEXT("ANHEBEN") : TEXT("ABSENKEN"))
				: FString::Printf(TEXT("Q: %s ANKUPPELN"), ImplementName);
			Canvas->DrawText(GEngine->GetSmallFont(), MachinePrompt, PX + 16.f, PY + 155.f);
		}
		if (bSeederTractor && Tractor->IsMachineAttached())
			Canvas->DrawText(GEngine->GetSmallFont(), TEXT("B: SÄMASCHINE EIN/AUS"), PX + 16.f, PY + 177.f);
	}
	else
	{
		DrawRect(PX, PY, 290.f, 145.f, FLinearColor(.07f, .11f, .08f, .88f));
		Canvas->SetDrawColor(235, 239, 220, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("ZU FUSS"), PX + 16.f, PY + 14.f, 1.35f, 1.35f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("WASD: LAUFEN   F: SPRINT"), PX + 16.f, PY + 42.f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("MAUS: UMSCHAUEN   RAD: ZOOM"), PX + 16.f, PY + 61.f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("LEERTASTE: SPRINGEN"), PX + 16.f, PY + 80.f);
		if (NearbyTractor)
			Canvas->DrawText(GEngine->GetSmallFont(), TEXT("E: IN BULLDOG EINSTEIGEN"), PX + 16.f, PY + 99.f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("TAB: NÄCHSTER BULLDOG"), PX + 16.f, PY + 118.f);
		const FString MenuKey = GetMappedKey(FMenuBinding{ TEXT("ALLGEMEIN"), TEXT("Menü öffnen / schließen"), TEXT("MenuToggle"), false, 0.f, EKeys::P }).GetDisplayName().ToString();
		Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("%s: MENÜ"), *MenuKey), PX + 16.f, PY + 137.f);
	}
	if (Driving && Tractor->IsSeederAttached())
	{
		const float SX = PX - 154.f;
		const float SY = Canvas->ClipY - 112.f;
		DrawRect(SX, SY, 146.f, 102.f, FLinearColor(.055f, .075f, .045f, .94f));
		Canvas->SetDrawColor(228, 234, 215, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), Tractor->IsSeederActive() ? TEXT("SÄEN: AN") : TEXT("SÄEN: AUS"), SX + 8.f, SY + 6.f);
		const float MidY = SY + 55.f + (Tractor->IsMachineLowered() ? 9.f : 0.f);
		const FLinearColor TractorIcon(.16f, .36f, .11f, 1.f);
		const FLinearColor FrameIcon(.65f, .035f, .025f, 1.f);
		const FLinearColor HopperIcon = Tractor->IsSeederActive() ? FLinearColor(1.f, .30f, .015f, 1.f) : FLinearColor(.66f, .08f, .045f, 1.f);
		DrawRect(SX + 12.f, MidY + 10.f, 38.f, 13.f, TractorIcon);
		DrawRect(SX + 20.f, MidY - 1.f, 20.f, 13.f, TractorIcon);
		DrawRect(SX + 17.f, MidY + 21.f, 12.f, 12.f, FLinearColor(.025f, .03f, .028f, 1.f));
		DrawRect(SX + 39.f, MidY + 19.f, 18.f, 18.f, FLinearColor(.025f, .03f, .028f, 1.f));
		DrawRect(SX + 49.f, MidY + 14.f, 65.f, 4.f, FrameIcon);
		for (int32 Row = 0; Row < 4; ++Row)
		{
			const float HopperX = SX + 61.f + Row * 14.f;
			DrawRect(HopperX, MidY - 7.f, 10.f, 15.f, HopperIcon);
			DrawRect(HopperX + 3.f, MidY + 8.f, 4.f, 13.f, FrameIcon);
		}
		Canvas->SetDrawColor(224, 230, 211, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), Tractor->IsMachineLowered() ? TEXT("4 REIHEN · 75 CM · AB") : TEXT("4 REIHEN · 75 CM · AUF"), SX + 8.f, SY + 82.f);
	}
	const float MX = 26.f, MY = Canvas->ClipY - 244.f, MS = 210.f;
	DrawRect(MX, MY, MS, MS, FLinearColor(.018f, .055f, .009f, .98f));
	DrawRect(MX + 2.f, MY + 2.f, MS - 4.f, 2.f, FLinearColor(.009f, .022f, .003f, 1.f));
	DrawRect(MX + 2.f, MY + MS - 4.f, MS - 4.f, 2.f, FLinearColor(.009f, .022f, .003f, 1.f));
	DrawRect(MX + 2.f, MY + 2.f, 2.f, MS - 4.f, FLinearColor(.009f, .022f, .003f, 1.f));
	DrawRect(MX + MS - 4.f, MY + 2.f, 2.f, MS - 4.f, FLinearColor(.009f, .022f, .003f, 1.f));
	Canvas->SetDrawColor(225, 230, 208, 255);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("WIESE · 4 × 4 KM"), MX + 8.f, MY + 8.f);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("M · FELDKARTE"), MX + 8.f, MY + 28.f);
	const FVector Position = CurrentPawn->GetActorLocation();
	const float PlayerX = MX + MS * (.5f + FMath::Clamp(Position.X / 400000.f, -.47f, .47f));
	const float PlayerY = MY + MS * (.5f - FMath::Clamp(Position.Y / 400000.f, -.47f, .47f));
	DrawRect(PlayerX - 3.f, PlayerY - 3.f, 7.f, 7.f, FLinearColor::White);
	if (!Tractor->IsMachineAttached())
	{
		const FVector Machine = Tractor->GetMachineMapLocation();
		const float MachineX = MX + MS * (.5f + FMath::Clamp(Machine.X / 400000.f, -.47f, .47f));
		const float MachineY = MY + MS * (.5f - FMath::Clamp(Machine.Y / 400000.f, -.47f, .47f));
		DrawRect(MachineX - 2.f, MachineY - 2.f, 5.f, 5.f, FLinearColor(.86f, .28f, .21f, 1.f));
	}
}
