#include "RallyDirt.h"
#include "RallyGame.h"
#include "RallySim.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void FRallyDirt::Gather(const FRallyView& V, const FRallySim& Sim, float Wet, float Dt)
{
	// For checking pictures: a fixed amount, of whatever the stage is made of here.
	static bool bRead = false; if (!bRead) { bRead = true; int32 P; if (FParse::Value(FCommandLine::Get(), TEXT("RallyTest="), P)) FParse::Value(FCommandLine::Get(), TEXT("RallyDirt="), Fixed); }
	const bool bSand = Sim.Stage && Sim.Stage->Country == rally::Land::Desert;
	const FLinearColor Soil = bSand ? FMath::Lerp(FLinearColor(.36f, .225f, .125f), FLinearColor(.13f, .070f, .036f), Wet) : FLinearColor(FMath::Lerp(.175f, .062f, Wet), FMath::Lerp(.126f, .042f, Wet), FMath::Lerp(.080f, .026f, Wet)); const FLinearColor White(.66f, .70f, .76f);
	if (Fixed >= 0) { const float Snowy = Sim.Stage ? (float)Sim.Stage->Trend(rally::Surf::Snow, V.S) : 0; const bool bTar = V.Wheels[2].On == rally::Surf::Tarmac; Earth = Fixed * (1 - Snowy); Slush = Fixed * Snowy; Tread = FMath::Lerp(Soil, White, Snowy); Tread.A = bTar ? .05f : FMath::Min(1.f, Fixed * 3); return; }
	if (V.S < rally::Stage::GridS + 17) { Earth = Slush = Tread.A = 0; return; }     // every start is a clean car
	if (Sim.Mode != ERallyMode::Run || Dt <= 0) return;
	const float Pace = FMath::Abs(V.Speed), Way = Pace * FMath::Min(Dt, .1f) / 1000;     // km
	for (const FRallyView::FWheel& W : V.Wheels)
	{
		if (!W.Ground) continue; using rally::Surf; const float Hard = Way * .25f * FMath::Min(.55f + Pace / 45, 1.5f) * (1 + .9f * FMath::Clamp(W.Rho - .8f, 0.f, 1.5f)); const bool bTar = W.On == Surf::Tarmac, bWhite = W.On == Surf::Snow || W.On == Surf::Ice;
		// The dirtier it is, the less of the new dirt stays. On gravel: about a quarter after the first kilometre, nine tenths after eight.
		if (bWhite) Slush += (1 - Slush) * Hard * (W.On == Surf::Ice ? .10f : .42f); else Earth += (1 - Earth) * Hard * (bTar ? .012f + .05f * Wet : W.On == Surf::Grass ? .25f : .34f) * (1 + .5f * Wet);
		if (!bWhite) Slush -= Slush * Way * .25f * (bTar ? .45f : .8f);     // snow drops off again
		// The tread has the colour of the ground after a few turns; tarmac wears it clean again.
		const float New = 1 - FMath::Exp(-Way * .25f * (bTar ? 9 : 45)); FLinearColor To = bWhite ? White : bTar ? Tread : Soil; To.A = bTar ? .04f : W.On == Surf::Ice ? .5f : .95f; Tread = FMath::Lerp(Tread, To, New);
	}
}

void FRallyDirt::Show(UMaterialInstanceDynamic* M, const FRallyView& V, float Long, float Wet, bool bOpen) const
{
	if (!M) return; const float All = 1 - (1 - Earth) * (1 - Slush);
	M->SetScalarParameterValue(TEXT("Dirt"), All); M->SetScalarParameterValue(TEXT("Snow"), All > 0 ? Slush / (Earth + Slush) : 0); M->SetScalarParameterValue(TEXT("Wet"), Wet); M->SetScalarParameterValue(TEXT("Wipers"), !bOpen);
	M->SetVectorParameterValue(TEXT("Tread"), Tread); M->SetVectorParameterValue(TEXT("Axles"), FLinearColor(V.Wheels[0].Z / Long, V.Wheels[2].Z / Long, bOpen, 0));
}

void FRallyDirt::Mark(ARallyCar& Car)
{
	for (UStaticMeshComponent* C : Car.Wheels) C->SetDefaultCustomPrimitiveDataFloat(1, 1);
	for (const TArray<TObjectPtr<UStaticMeshComponent>>* L : { &Car.Calipers, &Car.Arms, &Car.Shocks }) for (UStaticMeshComponent* C : *L) C->SetDefaultCustomPrimitiveDataFloat(1, 2);
}
