#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"

// Independent sample clock and noise seed. Never consume simulation random numbers.
void AHarborController::CoastalAudio()
{
    constexpr int32 Rate=22050;
    if (bPerfRun && !Sim.voyage) return;
    if (!Sim.voyage || bMenu || bPausedSim || Sim.phase!=Harbor::Sailing)
    {
        if (SeaSound && SeaSound->IsPlaying()) { SeaSound->Stop(); SeaWave->ResetAudio(); }
        if (GullSound && GullSound->IsPlaying()) { GullSound->Stop(); GullWave->ResetAudio(); }
        return;
    }
    if (!SeaWave)
    {
        auto Make=[this](TObjectPtr<USoundWaveProcedural>& Wave,TObjectPtr<UAudioComponent>& Sound,bool bSpatial)
        {
            Wave=NewObject<USoundWaveProcedural>(this);
            Wave->SetSampleRate(22050);
            Wave->NumChannels=1;
            Wave->Duration=INDEFINITELY_LOOPING_DURATION;
            Sound=NewObject<UAudioComponent>(Terrain.Get());
            Sound->bAutoActivate=false;
            Sound->bAutoDestroy=false;
            Sound->SetSound(Wave.Get());
            Sound->bAllowSpatialization=bSpatial;
            if (bSpatial)
            {
                Sound->bOverrideAttenuation=true;
                Sound->AttenuationOverrides.bSpatialize=true;
                Sound->AttenuationOverrides.bAttenuate=true;
                Sound->AttenuationOverrides.AttenuationShapeExtents=FVector(1000,0,0);
                Sound->AttenuationOverrides.FalloffDistance=21000.f;
            }
            Sound->RegisterComponent();
        };
        Make(SeaWave,SeaSound,false);
        Make(GullWave,GullSound,true);
    }
    if (SeaWave->GetAvailableAudioByteCount()<Rate/3)
    {
        TArray<int16> Samples;
        Samples.SetNumUninitialized(Rate/5);
        const double Engine=(FMath::Abs(Sim.port)+FMath::Abs(Sim.stbd))*.5;
        const double Wind=.012+.004*Sim.sea+.016*Harbor::rainOf(Sim);
        const double Port=Harbor::norm2d(Sim.x+1840,Sim.y+560)<2700 ? .012 : 0.;
        for (int16& Sample:Samples)
        {
            const double T=double(AudioSample++)/Rate;
            AudioSeed=AudioSeed*1664525u+1013904223u;
            const double Noise=double(AudioSeed)/2147483648.-1.;
            const double Water=Noise*(Wind+.017*(1.+FMath::Sin(1.37*T))+.003*FMath::Abs(Sim.u));
            const double Motors=Engine*(.085*FMath::Sin(358.*T)+.052*FMath::Sin(374.*T)+.026*FMath::Sin(713.*T));
            Sample=int16(28000.*(Water+Motors+Port*FMath::Sin(523.*T)));
        }
        SeaWave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
        if (!SeaSound->IsPlaying()) SeaSound->Play();
    }
    if (GullSound->IsPlaying() && !GullWave->GetAvailableAudioByteCount()) GullSound->Stop();
    if (Sim.time<NextGull) return;
    NextGull=Sim.time+Harbor::gullInterval(Sim)+FMath::Fmod(Sim.time*1.72,2.4);
    int32 Closest=-1;
    double Dist=22000.;
    FVector Location=FVector::ZeroVector;
    const int32 Count=Harbor::visibleGulls(Sim,QualityLevel);
    for (int32 I=0;I<Count;++I)
    {
        if (WorldState.bmode[I]>=1) continue;
        const FVector At=FVector(WorldState.bx[I],WorldState.by[I],WorldState.bz[I])*100;
        const double D=FVector::Dist(At,Camera207->GetActorLocation());
        if (D<Dist) { Dist=D; Location=At; Closest=I; }
    }
    if (Closest<0) return;
    GullSound->Stop();
    GullWave->ResetAudio();
    TArray<int16> Call;
    Call.SetNumUninitialized(Rate*2/3);
    for (int32 I=0;I<Call.Num();++I)
    {
        const double T=FMath::Fmod(double(I)/Rate,.333);
        const double Phase=2*Harbor::Pi*((1550.+Closest*7)*T-1460*T*T);
        const double Envelope=FMath::Sin(Harbor::Pi*FMath::Min(1.,T/.28));
        Call[I]=int16(5700.*Envelope*(FMath::Sin(Phase)+.30*FMath::Sin(2.*Phase)));
    }
    GullWave->QueueAudio(reinterpret_cast<const uint8*>(Call.GetData()),Call.Num()*sizeof(int16));
    GullSound->SetWorldLocation(Location);
    GullSound->Play();
}
