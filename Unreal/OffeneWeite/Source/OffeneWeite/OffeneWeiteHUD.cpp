#include "OffeneWeiteHUD.h"
#include "OffeneWeiteTractor.h"
#include "OffeneWeitePlayerCharacter.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "EngineUtils.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"

void AOffeneWeiteHUD::DrawHUD()
{
	Super::DrawHUD();
	APawn* CurrentPawn = GetOwningPlayerController() ? GetOwningPlayerController()->GetPawn() : nullptr;
	const AOffeneWeiteTractor* Tractor = Cast<AOffeneWeiteTractor>(CurrentPawn);
	if (!Tractor && GetWorld())
	{
		for (TActorIterator<AOffeneWeiteTractor> It(GetWorld()); It; ++It)
		{
			Tractor = *It;
			break;
		}
	}
	if (!Tractor || !CurrentPawn || !Canvas || !GEngine) return;
	auto DrawSolidRect = [this](float X, float Y, float Width, float Height)
	{
		FCanvasTileItem Item(FVector2D(X, Y), FVector2D(Width, Height), FLinearColor(Canvas->DrawColor));
		Canvas->DrawItem(Item);
	};

	const float PanelX = Canvas->ClipX - 310.f;
	const float PanelY = Canvas->ClipY - 190.f;
	if (CurrentPawn == Tractor)
	{
	Canvas->SetDrawColor(18, 28, 21, 220);
	DrawSolidRect(PanelX, PanelY, 290.f, 155.f);
	Canvas->SetDrawColor(235, 239, 220, 255);
	Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("%03.0f km/h"), Tractor->GetSpeedKmh()), PanelX + 16.f, PanelY + 14.f, 1.6f, 1.6f);
	Canvas->DrawText(GEngine->GetSmallFont(), FString::Printf(TEXT("%d U/min"), Tractor->GetEngineRpm()), PanelX + 16.f, PanelY + 56.f, 1.2f, 1.2f);
	const float RpmX = PanelX + 16.f;
	const float RpmY = PanelY + 82.f;
	const float RpmWidth = 258.f;
	Canvas->SetDrawColor(73, 156, 87, 255);
	DrawSolidRect(RpmX, RpmY, RpmWidth / 3.f, 7.f);
	Canvas->SetDrawColor(221, 177, 64, 255);
	DrawSolidRect(RpmX + RpmWidth / 3.f, RpmY, RpmWidth * 5.f / 12.f, 7.f);
	Canvas->SetDrawColor(194, 71, 57, 255);
	DrawSolidRect(RpmX + RpmWidth * 3.f / 4.f, RpmY, RpmWidth / 4.f, 7.f);
	Canvas->SetDrawColor(255, 255, 238, 255);
	const float NeedleX = RpmX + RpmWidth * Tractor->GetEngineRpm() / 2400.f;
	DrawSolidRect(NeedleX - 2.f, RpmY - 3.f, 4.f, 13.f);
	Canvas->SetDrawColor(235, 239, 220, 255);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("800"), RpmX + RpmWidth / 3.f - 7.f, RpmY + 9.f);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("1000"), RpmX + RpmWidth * 5.f / 12.f - 8.f, RpmY + 9.f);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("1800"), RpmX + RpmWidth * 3.f / 4.f - 8.f, RpmY + 9.f);
	Canvas->DrawText(GEngine->GetSmallFont(), Tractor->IsEngineRunning() ? TEXT("MOTOR LÄUFT") : TEXT("MOTOR AUS"), PanelX + 16.f, PanelY + 111.f);
	Canvas->DrawText(GEngine->GetSmallFont(), Tractor->IsReverseSelected() ? TEXT("R · RÜCKWÄRTS") : TEXT("F · VORWÄRTS"), PanelX + 16.f, PanelY + 133.f);
	}
	else
	{
		Canvas->SetDrawColor(18, 28, 21, 220);
		DrawSolidRect(PanelX, PanelY, 290.f, 82.f);
		Canvas->SetDrawColor(235, 239, 220, 255);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("ZU FUSS"), PanelX + 16.f, PanelY + 14.f, 1.35f, 1.35f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("WASD · BEWEGEN   MAUS · UMSCHAUEN"), PanelX + 16.f, PanelY + 42.f);
		Canvas->DrawText(GEngine->GetSmallFont(), TEXT("E · TRAKTOR EIN-/AUSSTEIGEN   LEERTASTE · SPRINGEN"), PanelX + 16.f, PanelY + 61.f);
	}

	const float MapX = 26.f;
	const float MapY = Canvas->ClipY - 244.f;
	const float MapSize = 210.f;
	Canvas->SetDrawColor(38, 55, 42, 200);
	DrawSolidRect(MapX, MapY, MapSize, MapSize);
	Canvas->SetDrawColor(225, 230, 208, 255);
	Canvas->DrawText(GEngine->GetSmallFont(), TEXT("KARTE · MASCHINEN"), MapX + 8.f, MapY + 8.f);
	const FVector Position = CurrentPawn->GetActorLocation();
	const float PlayerX = MapX + MapSize * (.5f + FMath::Clamp(Position.X / 461000.f, -.45f, .45f));
	const float PlayerY = MapY + MapSize * (.5f - FMath::Clamp(Position.Y / 456000.f, -.45f, .45f));
	Canvas->SetDrawColor(245, 249, 228, 255);
	DrawSolidRect(PlayerX - 3.f, PlayerY - 3.f, 7.f, 7.f);
	if (!Tractor->IsMachineAttached())
	{
		const FVector Machine = Tractor->GetMachineMapLocation();
		const float MachineX = MapX + MapSize * (.5f + FMath::Clamp(Machine.X / 461000.f, -.45f, .45f));
		const float MachineY = MapY + MapSize * (.5f - FMath::Clamp(Machine.Y / 456000.f, -.45f, .45f));
		Canvas->SetDrawColor(220, 72, 54, 255);
		DrawSolidRect(MachineX - 2.f, MachineY - 2.f, 5.f, 5.f);
	}
}
