#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"

// Every sound is a finished recording or a seamless loop (Tools/make_audio.py). The game only starts them
// and moves their volume, so a slow frame can not tear the sound. Simulation random numbers are never used.
UAudioComponent* AHarborController::Voice(const TCHAR* Name,double Reach)
{
    auto* Sound=NewObject<UAudioComponent>(this);
    Sound->bAutoActivate=false;
    Sound->bAutoDestroy=false;
    Sound->bIsUISound=true;                 // the pause screen fades the sound itself
    Sound->bAllowSpatialization=Reach>0;
    if (Reach>0)
    {
        Sound->bOverrideAttenuation=true;
        Sound->AttenuationOverrides.bSpatialize=true;
        Sound->AttenuationOverrides.bAttenuate=true;
        Sound->AttenuationOverrides.DistanceAlgorithm=EAttenuationDistanceModel::NaturalSound;
        Sound->AttenuationOverrides.AttenuationShapeExtents=FVector(Reach*6,0,0);
        Sound->AttenuationOverrides.FalloffDistance=float(Reach*100);
    }
    Sound->SetSound(LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Baltic/Sound/%s"),Name)));
    Sound->RegisterComponentWithWorld(GetWorld());
    return Sound;
}

void AHarborController::CoastalAudio()
{
    enum { Water, Wind, Surf, Engine, Port, Music, Loops };
    if (Beds.IsEmpty())
    {
        for (const TCHAR* Name : {TEXT("S_Woda"),TEXT("S_Wiatr"),TEXT("S_Przyboj"),TEXT("S_Maszyny"),TEXT("S_Port"),TEXT("S_Muzyka")})
            Beds.Add(Voice(Name,0));
        BedLevel.Init(0,Loops);
        for (int32 I=1;I<=9;++I) GullCalls.Add(LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Baltic/Sound/S_Mewa%d"),I)));
        for (int32 I=0;I<3;++I) Gulls.Add(Voice(TEXT("S_Mewa1"),320));
        for (int32 I=0;I<2;++I) Horns.Add(Voice(TEXT("S_Syrena"),2600));
        for (int32 I=0;I<Harbor::MaxCivil;++I) HornClock[I]=WorldState.chorn[I];
    }
    const bool bRun=!bMenu && !bPausedSim && Sim.phase==Harbor::Sailing;
    const FVector Ear=Camera207->GetActorLocation()*.01;
    const bool bSea=Sim.voyage!=0;
    const double Inside=InBridge() ? .30 : 1;
    const double Load=.5*(FMath::Abs(Sim.port)+FMath::Abs(Sim.stbd));
    double Goal[Loops]={};
    if (bMenu)
    {
        Goal[Music]=.60;
        Goal[Water]=.20;
        Goal[Port]=.12;
    }
    else if (bPausedSim) Goal[Music]=.28;
    else if (bRun)
    {
        const double Far=FVector::Dist(Ear,FVector(Sim.x,Sim.y,4));
        const double Near=1/(1+FMath::Square(FMath::Max(0.,Far-25)/70));
        Goal[Water]=(.22+.07*FMath::Abs(Sim.u)+(bSea ? .045*Sim.sea : 0))*Inside;
        Goal[Wind]=FMath::Clamp(.05+(bSea ? .085*Sim.sea+.15*Harbor::rainOf(Sim) : .02),0.,.95)*Inside;
        Goal[Engine]=(.16+.62*Load)*(InBridge() ? .55 : Near);
        // The beach of Uznam and the working port, by the distance from the listener.
        if (bSea)
        {
            const double Shore=Harbor::norm2d(Ear.X+820,FMath::Max(0.,FMath::Max(Ear.Y+930,-2050-Ear.Y)));
            Goal[Surf]=.75*(1-FMath::SmoothStep(90.,620.,Shore))*Inside;
            Goal[Port]=.95*(1-FMath::SmoothStep(700.,2300.,Harbor::norm2d(Ear.X+2150,Ear.Y+420)))*Inside;
        }
        else Goal[Port]=.5;
    }
    const double Dt=FMath::Min(.1,GetWorld()->GetDeltaSeconds());
    for (int32 I=0;I<Loops;++I)
    {
        double& Now=BedLevel[I];
        Now=FMath::FInterpTo(Now,Goal[I],Dt,I==Music ? 1.1 : 2.6);
        UAudioComponent* Bed=Beds[I];
        if (Now>.004)
        {
            Bed->SetVolumeMultiplier(float(Now));
            if (I==Engine) Bed->SetPitchMultiplier(float(.70+.42*Load));
            if (!Bed->IsPlaying()) Bed->Play();
        }
        else if (Goal[I]==0 && Bed->IsPlaying()) Bed->Stop();
    }
    // The helicopter is heard from its place, long before it is over the deck.
    if (!HeliSound) HeliSound=Voice(TEXT("S_Smiglowiec"),1500);
    const bool bRotor=bRun && Sim.mission==8 && Campaign.stage>=3 && Campaign.stage<=5;
    if (bRotor)
    {
        HeliSound->SetWorldLocation(FVector(Campaign.heliX,Campaign.heliY,Campaign.heliZ)*100);
        HeliSound->SetVolumeMultiplier(float(.8*(InBridge() ? .45 : 1)));
        if (!HeliSound->IsPlaying()) HeliSound->Play();
    }
    else if (HeliSound->IsPlaying()) HeliSound->FadeOut(1.5f,0);
    if (!bRun || !bSea) { NextGull=Sim.time+1; for (int32 I=0;I<Harbor::MaxCivil;++I) HornClock[I]=WorldState.chorn[I]; return; }

    // Signals of other vessels. The world starts a 30 or 120 s clock with every one of them.
    for (int32 I=0;I<Harbor::MaxCivil;++I)
    {
        const double Was=HornClock[I];
        HornClock[I]=WorldState.chorn[I];
        if (WorldState.chorn[I]<Was+5) continue;
        UAudioComponent* Horn=Horns[I%Horns.Num()];
        Horn->Stop();
        Horn->SetWorldLocation(FVector(WorldState.cx[I],WorldState.cy[I],12)*100);
        Horn->SetPitchMultiplier(Harbor::bigShip(I) || I==0 ? .80f : Harbor::cityFerry(I) ? 1.06f : 1.5f);
        Horn->SetVolumeMultiplier(float((Harbor::CivilLength[I]>40 ? 1. : .55)*(InBridge() ? .6 : 1)));
        Horn->Play();
    }
    if (Sim.time<NextGull) return;
    NextGull=Sim.time+Harbor::gullInterval(Sim)*TimeFactor*(.6+.8*FMath::Frac(Sim.time*7.31));
    int32 Closest=-1;
    double Dist=300;
    FVector Location=FVector::ZeroVector;
    const int32 Count=Harbor::visibleGulls(Sim,QualityLevel);
    for (int32 I=0;I<Count;++I)
    {
        if (WorldState.bmode[I]>=1) continue;
        const FVector At(WorldState.bx[I],WorldState.by[I],WorldState.bz[I]);
        const double D=FVector::Dist(At,Ear)*(.7+.6*FMath::Frac(Sim.time*3.7+I*.37));
        if (D<Dist) { Dist=D; Location=At*100; Closest=I; }
    }
    if (Closest<0) return;
    UAudioComponent* Gull=nullptr;
    for (const auto& G : Gulls) if (!G->IsPlaying()) { Gull=G; break; }
    if (!Gull) return;                      // never cut a cry short
    const int32 Pick=int32(FMath::Frac(Sim.time*13.7+Closest*.19)*GullCalls.Num())%GullCalls.Num();
    Gull->SetSound(GullCalls[Pick]);
    Gull->SetPitchMultiplier(float(.93+.14*FMath::Frac(Sim.time*5.1)));
    Gull->SetVolumeMultiplier(float(.55*Inside));
    Gull->SetWorldLocation(Location);
    Gull->Play();
}
