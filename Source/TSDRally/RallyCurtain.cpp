#include "RallyCurtain.h"
#include "RallyGame.h"
#include "RallySim.h"
#include "RallyVr.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GlobalRenderResources.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TextureResource.h"
#include "UnrealClient.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallyCurtain, Log, All);
enum { PicGravel, PicTarmac, PicSnow, PicMixed, PicStart, PicRain, PicDesert, PicMountain };

void URallyCurtain::Open(ARallyGame& Game, bool bInOff)
{
	bOff = bInOff; if (bOff) return; for (const TCHAR* N : { TEXT("Gravel"), TEXT("Tarmac"), TEXT("Snow"), TEXT("Mixed"), TEXT("Start"), TEXT("Rain"), TEXT("Desert"), TEXT("Mountain") }) Pictures.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Rally/Screens/%s.%s"), N, N)));
	Turn = FMath::RandRange(0, 99);
}

bool URallyCurtain::Ready(ARallyGame& Game)
{
	if (bOff) return true; const FRallySim& Sim = *Game.Sim;
	if (State != EState::Up)
	{
		const int32 Map = Sim.Map; const bool bWet = Sim.Stage->Wet; Picture = bBoot || Map == rally::Stage::Lab ? PicStart : bWet && Map != rally::Stage::Desert ? PicRain : Map == rally::Stage::Desert ? PicDesert : Map == rally::Stage::Mountain ? PicMountain : Map; State = EState::Up; Drawn = 0; bFull = bBoot || Sim.Mode == ERallyMode::Run; Since = FPlatformTime::Seconds();
		TArray<FString> L{ TEXT("Early costs as much as late: one point for every second."), TEXT("Hidden controls can be anywhere. Stay on time all the way, not just at the finish."), TEXT("Less than a quarter of a second early or late counts as spot on."), TEXT("The target speed changes along the stage. The clock shows the new one right away."),
			TEXT("Credits buy paint, wheels and headlights in the garage's style shop."), TEXT("Faster average speeds pay more credits.") };
		if (const FString K = Sim.KeyName("reset"); K != TEXT("-")) L.Add(FString::Printf(TEXT("Stuck off the road? %s puts the car back on it."), *K)); if (bWet) L = { TEXT("Wet roads are slippery, so the target speeds are lower. Brake early.") }; if (Map == rally::Stage::Desert) L.Add(TEXT("Blown sand drags at the wheels. Go in straight and keep your foot down.")); if (Map == rally::Stage::Mountain) L.Add(TEXT("Falcon Pass starts on tarmac and turns to gravel on the way up. Less grip, longer braking.")); if (Map == rally::Stage::Lab) L = { TEXT("Nothing is timed here. Feel every surface and bump at your own pace.") };
		if (Sim.bFree) L = { TEXT("Free drive: no clock and no controls. Take the road at your own pace.") };
		Tip = L[Turn++ % L.Num()];
	}
	return Drawn >= 2 || FPlatformTime::Seconds() - Since > 1;      // a window that is not being drawn must not hold up the game
}

void URallyCurtain::Snap() { static FString Name; static const bool bKeep = FParse::Value(FCommandLine::Get(), TEXT("RallyCurtainShots="), Name); static int32 No = 0; if (bKeep) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Shots") / FString::Printf(TEXT("%s%d.png"), *Name, No++), true, false); }

void URallyCurtain::Built() { if (bOff) return; UE_LOG(LogRallyCurtain, Display, TEXT("Stage built behind picture %d in %.2f s, full %d"), Picture, FPlatformTime::Seconds() - Since, bFull); State = EState::Settling; Since = FPlatformTime::Seconds(); }

float URallyCurtain::Alpha() const { return State == EState::Down ? 0.f : State == EState::Fading ? 1 - (float)FMath::Clamp((FPlatformTime::Seconds() - Since) / .45, 0.0, 1.0) : 1.f; }

void URallyCurtain::Step(ARallyGame& Game)
{
	if (bOff) return; FRallySim& Sim = *Game.Sim; const double Now = FPlatformTime::Seconds(); const bool bRun = Sim.Mode == ERallyMode::Run;
	if (bRun && State != EState::Down && State != EState::Fading) bFull = true;                                  // Start was pressed before it was done
	// The light and the fine detail of the trees need a moment after the stage is there.
	if (State == EState::Settling && Now - Since > (bBoot ? 2.2 : bFull ? 1.4 : 1.0)) { State = EState::Fading; Since = Now; if (bRun && Now - Sim.ToastAt < 6) Sim.ToastAt = Now; }
	if (State == EState::Fading && Now - Since > .45) { State = EState::Down; bBoot = bFull = false; }
	Sim.bHold = State == EState::Up || State == EState::Settling;
}

bool URallyCurtain::Under(UCanvas& C, const ARallyGame& Game) 
{
	if (State == EState::Down || (bFull && State == EState::Fading)) return false; Paint(C, Game, Alpha()); Drawn++;
	if (State == EState::Up && Drawn == 1) Snap();
	return bFull;
}
void URallyCurtain::Over(UCanvas& C, const ARallyGame& Game) { if (bFull && State == EState::Fading) Paint(C, Game, Alpha()); }

void URallyCurtain::Paint(UCanvas& C, const ARallyGame& Game, float A)
{
	const float W = C.ClipX, H = C.ClipY, U = H / 1080, Side = FMath::Max(0.f, (W - H * 16 / 9) / 2); const FRallySim& Sim = *Game.Sim;
	auto Box = [&](float X, float Y, float Wd, float Ht, FLinearColor Col) { Col.A *= A; FCanvasTileItem I(FVector2D(X, Y), GWhiteTexture, FVector2D(Wd, Ht), Col); I.BlendMode = GRallyBlend; C.DrawItem(I); };
	if (UTexture2D* T = Pictures.IsValidIndex(Picture) ? Pictures[Picture].Get() : nullptr; T && T->GetResource())
	{
		// Fills the screen: a narrower screen shows the middle of the picture.
		const float Pa = (float)T->GetSizeX() / T->GetSizeY(), Sa = W / H; const FVector2D Part = Sa < Pa ? FVector2D(Sa / Pa, 1) : FVector2D(1, Pa / Sa), From = (FVector2D(1, 1) - Part) / 2;
		FCanvasTileItem I(FVector2D::ZeroVector, T->GetResource(), FVector2D(W, H), From, From + Part, FLinearColor(1, 1, 1, A)); I.BlendMode = GRallyBlend; C.DrawItem(I);
	}
	else Box(0, 0, W, H, FLinearColor(.006f, .009f, .014f));
	static TSharedPtr<const FCompositeFont> Faces[3]; static TStrongObjectPtr<UFont> Carrier; if (!Carrier) { Carrier.Reset(NewObject<UFont>()); Carrier->FontCacheType = EFontCacheType::Runtime; const TCHAR* F[] = { TEXT("Medium"), TEXT("SemiBold"), TEXT("BoldItalic") }; for (int32 I = 0; I < 3; I++) Faces[I] = MakeShared<FStandaloneCompositeFont>(NAME_None, FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Rally/Fonts/BarlowCondensed-") + F[I] + TEXT(".ttf")), EFontHinting::Default, EFontLoadingPolicy::LazyLoad); }
	auto Text = [&](const FString& T, float X, float Y, float Size, FLinearColor Col, int32 Face, float Align = 0) { const FSlateFontInfo L(Faces[Face], FMath::Max(6.f, FMath::RoundToFloat(Size * U * .75f))); Col.A *= A; const float Wd = (float)FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, L).X; FCanvasTextItem I(FVector2D(FMath::RoundToFloat(X - Wd * Align), FMath::RoundToFloat(Y)), FText::FromString(T), L, Col); I.Font = Carrier.Get(); I.BlendMode = SE_BLEND_Translucent; I.EnableShadow(FLinearColor(0, 0, 0, .45f * A), FVector2D(2 * U, 2 * U)); C.DrawItem(I); return Wd; };
	auto Slab = [&](float X, float Y, float Wd, float Ht, FLinearColor Col) { Col.A *= A; const float K = Ht * .22f; for (int32 I = 0; I < 2; I++) { FCanvasTriangleItem T(FVector2D(X + K, Y), I ? FVector2D(X + Wd, Y + Ht) : FVector2D(X + Wd + K, Y), I ? FVector2D(X, Y + Ht) : FVector2D(X + Wd, Y + Ht), GWhiteTexture); T.SetColor(Col); T.BlendMode = GRallyBlend; C.DrawItem(T); } };
	const FLinearColor White(1, 1, 1, .97f), Soft(.80f, .83f, .87f, .95f), Amber(1, .47f, .05f); const float Beat = (float)FMath::Fmod(FPlatformTime::Seconds() * 1.6, 1.0) * 5;
	auto Busy = [&](float Right, float Y, const TCHAR* What) { const float Bw = 20 * U, Step = 30 * U; for (int32 I = 0; I < 5; I++) { const float D = FMath::Fmod(Beat - I + 5, 5.f); Slab(Right - (5 - I) * Step, Y, Bw, 26 * U, FLinearColor(Amber.R, Amber.G, Amber.B, .25f + .75f * FMath::Clamp(1 - D / 3, 0.f, 1.f))); } Text(What, Right - 5 * Step - 18 * U, Y - 6 * U, 30, Soft, 1, 1); };
	const TCHAR* What = State == EState::Up ? TEXT("Building the stage") : TEXT("Getting ready");
	if (!bFull) { Box(0, 0, W, H, FLinearColor(0, 0, 0, .18f)); Busy(W - 60 * U, H - 175 * U, What); return; }
	const int32 N = 60; for (int32 I = 0; I < N; I++) { const float Q = (I + .5f) / N, Y0 = FMath::FloorToFloat(H * (.45f + .55f * I / N)), Y1 = FMath::FloorToFloat(H * (.45f + .55f * (I + 1) / N)); Box(0, Y0, W, Y1 - Y0, FLinearColor(.004f, .006f, .010f, .86f * Q * Q * (3 - 2 * Q))); }
	const float X = Side + 90 * U;
	if (bBoot) { Text(TEXT("TSD RALLY"), X - 8 * U, H - 372 * U, 190, White, 2); Slab(X, H - 148 * U, 190 * U, 10 * U, Amber); Text(TEXT("TIME   SPEED   DISTANCE"), X + 216 * U, H - 165 * U, 36, Soft, 1); }
	else
	{
		const rally::Stage& St = *Sim.Stage; const FString Name = UTF8_TO_TCHAR(St.Name.c_str()); FString Facts = FString::Printf(TEXT("%.1f km"), (St.FinishS - St.StartS) / 1000.0); if (St.Timed()) Facts += FString(TEXT("    ")) + UTF8_TO_TCHAR(rally::Tsd::Paces[St.Pace].Name) + TEXT(" speed"); if (Sim.Cfg.Weather == 1) Facts += Sim.Map == 2 ? TEXT("    Snowfall") : TEXT("    Rain");
		Text(Name.ToUpper(), X - 6 * U, H - 322 * U, 140, White, 2); Slab(X, H - 148 * U, 130 * U, 10 * U, Amber); Text(Facts, X + 156 * U, H - 165 * U, 36, Soft, 1); Text(TEXT("TSD RALLY"), X - 3 * U, 60 * U, 62, White, 2);
	}
	Text(Tip, X, H - 104 * U, 34, White, 0); Busy(W - Side - 90 * U, H - 92 * U, What);
}
