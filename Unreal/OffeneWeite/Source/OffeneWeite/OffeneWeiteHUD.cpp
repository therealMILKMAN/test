#include "OffeneWeiteHUD.h"
#include "OffeneWeiteGameMode.h"
#include "OffeneWeiteTractor.h"
#include "OffeneWeitePlayerCharacter.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerController.h"

void AOffeneWeiteHUD::BeginPlay()
{
	Super::BeginPlay();
	if (APlayerController* PC = GetOwningPlayerController())
	{
		EnableInput(PC);
		PC->bShowMouseCursor = true;
		PC->SetInputMode(FInputModeGameAndUI());
		if (InputComponent)
		{
			InputComponent->BindAction(TEXT("MenuClick"), IE_Pressed, this, &AOffeneWeiteHUD::HandleMenuClick);
			InputComponent->BindAction(TEXT("MenuToggle"), IE_Pressed, this, &AOffeneWeiteHUD::HandleMenuToggle);
		}
	}
}

void AOffeneWeiteHUD::HandleMenuToggle()
{
	if (AOffeneWeiteGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>() : nullptr) Mode->ToggleMenu();
}

void AOffeneWeiteHUD::HandleMenuClick()
{
	AOffeneWeiteGameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AOffeneWeiteGameMode>() : nullptr;
	APlayerController* PC = GetOwningPlayerController();
	if (!Mode || !Mode->IsMainMenuOpen() || !PC) return;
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
		const float CX = Canvas->ClipX * .5f, Top = Canvas->ClipY * .36f;
		DrawRect(0.f, 0.f, Canvas->ClipX, Canvas->ClipY, FLinearColor(.015f, .035f, .03f, .82f));
		DrawRect(CX - 270.f, Top - 110.f, 540.f, 500.f, FLinearColor(.06f, .12f, .09f, .98f));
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
		Canvas->SetDrawColor(168, 185, 157, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("Lautstärke anklicken · Anzeige umschalten · P zurück"), CX - 170.f, Top + 352.f);
		return;
	}

	APawn* CurrentPawn = GetOwningPlayerController() ? GetOwningPlayerController()->GetPawn() : nullptr;
	const AOffeneWeiteTractor* Tractor = Cast<AOffeneWeiteTractor>(CurrentPawn);
	if (!Tractor)
		for (TActorIterator<AOffeneWeiteTractor> It(GetWorld()); It; ++It) { Tractor = *It; break; }
	if (!Tractor || !CurrentPawn) return;
	const bool Driving = CurrentPawn == Tractor;
	const float PX = Canvas->ClipX - 310.f, PY = Canvas->ClipY - 190.f;
	if (Driving)
	{
		DrawRect(PX, PY, 290.f, 155.f, FLinearColor(.07f, .11f, .08f, .88f));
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
	}
	else
	{
		DrawRect(PX, PY, 290.f, 102.f, FLinearColor(.07f, .11f, .08f, .88f));
		Canvas->SetDrawColor(235, 239, 220, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("ZU FUSS"), PX + 16.f, PY + 14.f, 1.35f, 1.35f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("WASD · BEWEGEN   MAUS · UMSCHAUEN"), PX + 16.f, PY + 42.f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("E · EIN-/AUSSTEIGEN   LEERTASTE · SPRINGEN"), PX + 16.f, PY + 61.f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("P · MENÜ / SPIEL SPEICHERN"), PX + 16.f, PY + 80.f);
	}
	const float MX = 26.f, MY = Canvas->ClipY - 244.f, MS = 210.f;
	DrawRect(MX, MY, MS, MS, FLinearColor(.15f, .22f, .17f, .82f));
	Canvas->SetDrawColor(225, 230, 208, 255);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("KARTE · MASCHINEN"), MX + 8.f, MY + 8.f);
	const FVector Position = CurrentPawn->GetActorLocation();
	const float PlayerX = MX + MS * (.5f + FMath::Clamp(Position.X / 461000.f, -.45f, .45f));
	const float PlayerY = MY + MS * (.5f - FMath::Clamp(Position.Y / 456000.f, -.45f, .45f));
	DrawRect(PlayerX - 3.f, PlayerY - 3.f, 7.f, 7.f, FLinearColor::White);
	if (!Tractor->IsMachineAttached())
	{
		const FVector Machine = Tractor->GetMachineMapLocation();
		const float MachineX = MX + MS * (.5f + FMath::Clamp(Machine.X / 461000.f, -.45f, .45f));
		const float MachineY = MY + MS * (.5f - FMath::Clamp(Machine.Y / 456000.f, -.45f, .45f));
		DrawRect(MachineX - 2.f, MachineY - 2.f, 5.f, 5.f, FLinearColor(.86f, .28f, .21f, 1.f));
	}
}
