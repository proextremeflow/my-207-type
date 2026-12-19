#include "HarborGame.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Scripted performance run for the native build. Start the game with -PerfRun.
// Each stage starts a voyage, warms up, then records the real frame time of every frame.
// Results go to Saved/Perf/MY207-perf-<date>.csv. Screenshots go to Saved/Screenshots.
namespace
{
struct FPerfStage { int32 Preset; int32 Weather; double Clock; double Fog; const TCHAR* Name; double X=0,Y=0,Yaw=0; };
const FPerfStage Stages[]={
    {4,0,780,0,TEXT("open_sea_B0_noon")},
    {4,5,780,0,TEXT("open_sea_B5_noon")},
    {4,10,780,0,TEXT("open_sea_B10_noon")},
    {2,3,780,0,TEXT("city_swinoujscie_B3_noon")},
    {1,5,1290,0,TEXT("river_mouth_B5_sunset")},
    {2,3,1380,.5,TEXT("city_swinoujscie_night_fog")},
    {2,3,780,0,TEXT("ferry_crossing_B3_noon"),-2500,-1050,-115},
    {1,2,840,0,TEXT("stawa_mlyny_B2_day")},
};
constexpr double Warmup=6.0;
double Window=30.0;                 // -PerfWindow=10 shortens it, -PerfStages=3+6 picks the stages
TArray<int32> Picked;
}

void AHarborController::PerfStart(int32 Index)
{
    const FPerfStage& P=Stages[Picked[Index]];
    MenuWeather=P.Weather;
    StartAttempt(false,P.Preset);
    if (P.X!=0) { Sim.x=P.X; Sim.y=P.Y; Sim.yaw=P.Yaw*Harbor::Rad; Sim.u=0; Harbor::neutral(Sim); }
    Harbor::setWeather(Sim,P.Weather);
    Sim.sea=Sim.seaGoal;
    Sim.maxSea=Sim.sea;
    Harbor::setClock(Sim,P.Clock);
    Harbor::setFog(Sim,P.Fog);
    bGunner=false;
    ViewIndex=1;
    PerfStage=Index;
    PerfClock=0;
    bPerfShot=false;
    PerfFrames.Reset();
}

void AHarborController::PerfTick(float DeltaSeconds)
{
    if (PerfStage<0)
    {
        if (!bRegionReady) return;
        FString List;
        TArray<FString> Parts;
        FParse::Value(FCommandLine::Get(),TEXT("PerfWindow="),Window);
        if (FParse::Value(FCommandLine::Get(),TEXT("PerfStages="),List)) List.ParseIntoArray(Parts,TEXT("+"));
        for (const FString& One : Parts) Picked.Add(FMath::Clamp(FCString::Atoi(*One),0,int32(UE_ARRAY_COUNT(Stages))-1));
        if (Picked.IsEmpty()) for (int32 I=0;I<int32(UE_ARRAY_COUNT(Stages));++I) Picked.Add(I);
        ConsoleCommand(TEXT("r.VSync 0"));
        ConsoleCommand(TEXT("t.MaxFPS 0"));
        FIntPoint Size(0,0);
        if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport) Size=GEngine->GameViewport->Viewport->GetSizeXY();
        PerfReport=FString::Printf(TEXT("# MY207 PerfRun %s\n# cpu,%s\n# gpu,%s\n# resolution,%dx%d\n# scalability,%d\n"),
            *FDateTime::Now().ToString(),*FPlatformMisc::GetCPUBrand(),*FPlatformMisc::GetPrimaryGPUBrand(),Size.X,Size.Y,QualityLevel);
        PerfReport+=TEXT("stage,frames,mean_ms,p50_ms,p95_ms,p99_ms,max_ms,mean_fps,low1_fps,frames_over_16_7ms_pct\n");
        PerfStart(0);
        return;
    }
    PerfClock+=DeltaSeconds;
    if (!bPerfShot && PerfClock>Warmup-2.0)
    {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("MY207_%s.png"),Stages[Picked[PerfStage]].Name),false,true,false);
        bPerfShot=true;
    }
    if (PerfClock>Warmup) PerfFrames.Add(DeltaSeconds*1000.f);
    if (PerfClock<Warmup+Window) return;
    TArray<float> Sorted=PerfFrames;
    Sorted.Sort();
    const int32 N=Sorted.Num();
    double Sum=0;
    int32 Over=0;
    for (float Ms : Sorted) { Sum+=Ms; Over+=Ms>16.667f ? 1 : 0; }
    auto At=[&Sorted,N](double Q){ return N ? Sorted[FMath::Clamp(int32(Q*(N-1)),0,N-1)] : 0.f; };
    const double Mean=N ? Sum/N : 0;
    PerfReport+=FString::Printf(TEXT("%s,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.1f,%.1f,%.2f\n"),Stages[Picked[PerfStage]].Name,N,Mean,At(.5),At(.95),At(.99),
        N ? Sorted[N-1] : 0.f,Mean>0 ? 1000.0/Mean : 0.0,At(.99)>0 ? 1000.0/At(.99) : 0.0,N ? 100.0*Over/N : 0.0);
    PerfReport+=FString::Printf(TEXT("# frames,%s"),Stages[Picked[PerfStage]].Name);
    for (float Ms : PerfFrames) PerfReport+=FString::Printf(TEXT(",%.3f"),Ms);
    PerfReport+=TEXT("\n");
    if (PerfStage+1<Picked.Num()) PerfStart(PerfStage+1);
    else PerfFinish();
}

void AHarborController::PerfFinish()
{
    const FString Path=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Perf"),
        FString::Printf(TEXT("MY207-perf-%s.csv"),*FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))));
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    if (!FFileHelper::SaveStringToFile(PerfReport,*Path))
    {
        UE_LOG(LogTemp,Error,TEXT("MY207 PerfRun could not write %s"),*Path);
        bPerfRun=false;
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("MY207 PerfRun written to %s"),*Path);
    bPerfRun=false;
    FPlatformMisc::RequestExitWithStatus(false,0);
}
