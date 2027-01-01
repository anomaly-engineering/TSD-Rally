#include "RallyCinema.h"
#include "RallyGame.h"
#include "RallyVr.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GlobalRenderResources.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "MediaTexture.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"

DEFINE_LOG_CATEGORY_STATIC(LogRallyCinema, Log, All);

FString URallyCinema::File(bool bIntro) { return FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Rally/Film") / (bIntro ? TEXT("TSD Rally - Intro.mp4") : TEXT("TSD Rally - How to play.mp4"))); }

void URallyCinema::FirstStart(ARallyGame& Game, bool bTest)
{
	if (bTest ? !FParse::Param(FCommandLine::Get(), TEXT("RallyIntro")) : (bool)Game.Sim->Cfg.IntroSeen) return;
	// Remembered at once: if this PC cannot play it, the game must not try again on every start.
	if (Play(Game, true) && !bTest) { Game.Sim->Cfg.IntroSeen = true; Game.Sim->Cfg.Save(); }
}

bool URallyCinema::Play(ARallyGame& Game, bool bIntro)
{
	if (bOn) return true; const FString F = File(bIntro); if (!FPaths::FileExists(F)) { UE_LOG(LogRallyCinema, Display, TEXT("No film at %s"), *F); return false; }
	if (!Player)
	{
		Player = NewObject<UMediaPlayer>(this); Player->PlayOnOpen = true; Player->SetLooping(false); Player->OnMediaOpenFailed.AddDynamic(this, &URallyCinema::Failed); Player->OnEndReached.AddDynamic(this, &URallyCinema::Ended);
		Picture = NewObject<UMediaTexture>(this); Picture->AutoClear = true; Picture->ClearColor = FLinearColor::Black; Picture->NewStyleOutput = true; Picture->SetMediaPlayer(Player); Picture->UpdateResource();
		Sound = NewObject<UMediaSoundComponent>(&Game); Sound->bAllowSpatialization = false; Sound->bIsUISound = true; Sound->SetMediaPlayer(Player); Sound->RegisterComponent();
		if (FParse::Param(FCommandLine::Get(), TEXT("RallyQuiet"))) Sound->SetEnableEnvelopeFollowing(true);      // a silent check that sound arrives, as for the menu's music
	}
	bOn = true; bShown = bDone = false; Since = FPlatformTime::Seconds(); Ticks = Late = 0; Took = 0; Slow = Loud = 0; Held.Reset(); Sound->SetVolumeMultiplier(0); Told = 0; Sound->Start();
	if (!Player->OpenFile(F)) { UE_LOG(LogRallyCinema, Warning, TEXT("The film cannot be opened")); Stop(); return false; }
	// The stage behind it need not be drawn meanwhile.
	if (GEngine && GEngine->GameViewport && !Game.Vr->On()) GEngine->GameViewport->bDisableWorldRendering = true; UE_LOG(LogRallyCinema, Display, TEXT("The film starts: %s"), *FPaths::GetBaseFilename(F)); return true;
}

void URallyCinema::Stop()
{
	if (!bOn) return; bOn = false; if (Player) Player->Close(); if (Sound) Sound->Stop(); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->bDisableWorldRendering = false;
	UE_LOG(LogRallyCinema, Display, TEXT("The film ends after %.1f s: %.2f ms a frame, the slowest %.1f ms, %d of %d over 16.7 ms; sound up to %.3f at volume %.2f"), FPlatformTime::Seconds() - Since, Ticks ? Took / Ticks * 1000 : 0., Slow * 1000, Late, Ticks, Loud, Told);
}

void URallyCinema::Failed(FString Url) { UE_LOG(LogRallyCinema, Warning, TEXT("The film cannot be played: %s"), *Url); bDone = true; }
void URallyCinema::Ended() { bDone = true; }

bool URallyCinema::Key(const FInputKeyEventArgs& Args)
{
	if (!bOn) return false; if (Args.Key.IsAxis1D() || Args.Key.IsAxis2D()) return true;
	// Alt belongs to Windows: switching to another program does not end the film.
	if (Args.Event == IE_Pressed && Args.Key != EKeys::LeftAlt && Args.Key != EKeys::RightAlt) Stop(); return true;
}

void URallyCinema::Step(ARallyGame& Game, float Dt)
{
	FRallySim& Sim = *Game.Sim; if (Sim.bHowTo || Sim.bIntro) { const bool bIntro = Sim.bIntro; Sim.bHowTo = Sim.bIntro = false; Play(Game, bIntro); } if (!bOn) return;
	const double Age = FPlatformTime::Seconds() - Since; if (Player->IsPlaying() && Player->GetTime().GetTotalSeconds() > .02) bShown = true;
	if (bShown && Age > 2) { Ticks++; Slow = FMath::Max(Slow, Dt); Late += Dt > 1.f / 60 ? 1 : 0; Took += Dt; }
	if (bDone || (!bShown && Age > 6)) { if (!bShown) UE_LOG(LogRallyCinema, Warning, TEXT("No picture came, so on to the menu")); Stop(); return; }
	// The game's volume at its middle setting is the film's own level or nearly so; the menu's music gets a moment to fade out first.
	const float Want = FMath::Clamp((float)Sim.Cfg.Volume * 1.6f, 0.f, 1.f); Told = FMath::FInterpConstantTo(Told, Want, FMath::Min(Dt, .1f), 2.5f); Sound->SetVolumeMultiplier(Told); Loud = FMath::Max(Loud, Sound->GetEnvelopeValue());
	// A button that was already down when the film began (a shifter in gear) does not count.
	if (Sim.Input)
	{
		const std::vector<rally::Pad> Pads = Sim.Input->Pads(); const bool bFirst = Held.Num() != (int32)Pads.size(); if (bFirst) Held.SetNum((int32)Pads.size()); bool bHit = false;
		for (int32 I = 0; I < Held.Num(); I++) { if (!Pads[I].Ok) { Held[I].Reset(); continue; } TArray<uint8> Now; for (const uint8_t B : Pads[I].Btn) Now.Add(B & 0x80); for (const uint32_t P : Pads[I].Pov) Now.Add(P < 36000 ? 1 : 0); if (Held[I].Num() == Now.Num() && Pads[I].Seen) for (int32 K = 0; K < Now.Num(); K++) bHit |= Now[K] && !Held[I][K]; Held[I] = MoveTemp(Now); }
		Sim.Input->TakePresses(); Sim.Input->TakeUp(); Sim.Input->TakeDown(); if (bHit) Stop();      // what the button does otherwise must not happen as well
	}
}

bool URallyCinema::Draw(UCanvas& C)
{
	if (!bOn) return false; const float W = C.ClipX, H = C.ClipY; FCanvasTileItem Back(FVector2D::ZeroVector, GBlackTexture, FVector2D(W, H), FLinearColor::White); Back.BlendMode = SE_BLEND_Opaque; C.DrawItem(Back); if (!bShown || !Picture->GetResource()) return true;
	const float Tw = Picture->GetSurfaceWidth(), Th = Picture->GetSurfaceHeight(); const float As = Tw > 8 && Th > 8 ? Tw / Th : 16.f / 9, Pw = FMath::RoundToFloat(FMath::Min(W, H * As)), Ph = FMath::RoundToFloat(FMath::Min(H, W / As)); const FVector2D At(FMath::RoundToFloat((W - Pw) / 2), FMath::RoundToFloat((H - Ph) / 2));
	FCanvasTileItem I(At, Picture->GetResource(), FVector2D(Pw, Ph), FLinearColor::White); I.BlendMode = SE_BLEND_Opaque; C.DrawItem(I);
	// The hint stays small, in the corner, and goes after a while.
	const float Age = (float)(FPlatformTime::Seconds() - Since), Fade = FMath::Clamp(Age * 2, 0.f, 1.f) * FMath::Clamp(9 - Age, 0.f, 1.f); if (Fade <= 0) return true; const float U = H / 1080;
	static TSharedPtr<const FCompositeFont> Face; if (!Face) Face = MakeShared<FStandaloneCompositeFont>(NAME_None, FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Rally/Fonts/BarlowCondensed-Medium.ttf")), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	static TStrongObjectPtr<UFont> Carrier; if (!Carrier) { Carrier.Reset(NewObject<UFont>()); Carrier->FontCacheType = EFontCacheType::Runtime; }
	const FSlateFontInfo Letters(Face, FMath::Max(8.f, FMath::RoundToFloat(26 * U * .75f))); const FString Say = TEXT("Press any key to skip"); const double Tx = At.X + Pw - 40 * U - FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Say, Letters).X;
	FCanvasTextItem T(FVector2D(FMath::RoundToFloat(Tx), FMath::RoundToFloat(34 * U)), FText::FromString(Say), Letters, FLinearColor(1, 1, 1, .75f * Fade)); T.Font = Carrier.Get(); T.BlendMode = SE_BLEND_Translucent; T.EnableShadow(FLinearColor(0, 0, 0, .6f * Fade), FVector2D(1.5f * U, 1.5f * U));
	C.DrawItem(T); return true;
}