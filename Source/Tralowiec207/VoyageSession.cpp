#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
FString VoyageFile(int32 Index,bool bAuto)
{
    return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames"),
        FString::Printf(TEXT("NG%d-%s.sav"),Index,bAuto ? TEXT("auto") : TEXT("manual")));
}
FString ScoreSection(int32 Index)
{
    return FString::Printf(TEXT("MY207.Profile%d"),Index);
}
bool ReadVoyage(const FString& Path,Harbor::VoyageSave& State)
{
    if (IFileManager::Get().FileSize(*Path)!=Harbor::SaveBytes) return false;
    TArray<uint8> Bytes;
    return FFileHelper::LoadFileToArray(Bytes,*Path) && Harbor::decodeVoyage(State,Bytes.GetData(),Bytes.Num());
}
}

void AHarborController::ApplyQuality()
{
    UGameUserSettings* Settings=GEngine ? GEngine->GetGameUserSettings() : nullptr;
    if (!Settings) return;
    if (bAutoQuality)
    {
        Settings->RunHardwareBenchmark(5,1.f,1.f);
        Settings->ApplyHardwareBenchmarkResults();
        QualityLevel=FMath::Clamp(Settings->GetViewDistanceQuality(),0,3);
    }
    else
    {
        Settings->SetOverallScalabilityLevel(QualityLevel);
        Settings->ApplyNonResolutionSettings();
        Settings->SaveSettings();
    }
}

void AHarborController::SelectProfile(int32 Index)
{
    ProfileIndex=FMath::Clamp(Index,1,3);
    for (int32 I=1;I<=Harbor::NightReturn;++I)
    {
        ProfileBest[I]=0;
        GConfig->GetInt(*ScoreSection(ProfileIndex),*FString::Printf(TEXT("Best%d"),I),ProfileBest[I],GGameUserSettingsIni);
    }
    SaveNotice.Reset();
    SaveSettings();
}

Harbor::VoyageSave AHarborController::CaptureVoyage() const
{
    return {Sim,WorldState,Campaign,CampaignId,LaunchMission,LaunchPreset};
}

void AHarborController::SaveVoyage(bool bAutomatic)
{
    const FString File=VoyageFile(ProfileIndex,bAutomatic);
    const FString Temp=File+TEXT(".tmp");
    IFileManager& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(File),true);
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(Harbor::SaveBytes);
    Harbor::encodeVoyage(CaptureVoyage(),Bytes.GetData());
    Harbor::VoyageSave Check;
    bool bOk=FFileHelper::SaveArrayToFile(Bytes,*Temp) && ReadVoyage(Temp,Check);
    // Keep the last readable generation even if the primary was corrupt.
    if (bOk && ReadVoyage(File,Check))
        bOk=Files.Copy(*(File+TEXT(".bak")),*File,true)==COPY_OK;
    if (bOk) bOk=Files.Move(*File,*Temp,true);
    if (!bOk || !bAutomatic)
    {
        SaveNotice=bOk ? TEXT("Zapisano rejs") : TEXT("Nie udało się zapisać rejsu");
        NoticeUntil=Sim.time+4;
    }
}

bool AHarborController::LoadVoyage(bool bAutomatic)
{
    Harbor::VoyageSave Data;
    const FString File=VoyageFile(ProfileIndex,bAutomatic);
    const bool bPrimary=ReadVoyage(File,Data);
    if ((!bPrimary && !ReadVoyage(File+TEXT(".bak"),Data)) ||
        (Data.ship.voyage && (!bRegionReady || !Harbor::inArea(Region,Data.ship.x,Data.ship.y))))
    {
        SaveNotice=TEXT("Brak poprawnego zapisu dla tego profilu");
        return false;
    }
    StartAttempt(false,Data.ship.voyage);
    Sim=Data.ship;
    Sim.helm=0;
    WorldState=Data.life;
    Campaign=Data.play;
    CampaignId=Data.campaign;
    LaunchMission=Data.classic;
    LaunchPreset=Data.preset;
    bGunner=false;
    ShownClear=uint32(Sim.cleared);
    Checkpoint=CaptureVoyage();
    bHaveCheckpoint=true;
    NextAutoSave=Sim.time+60;
    SaveNotice=bPrimary ? TEXT("Wczytano rejs") : TEXT("Wczytano kopię zapasową");
    NoticeUntil=Sim.time+4;
    return true;
}

void AHarborController::StartCampaign(int32 Id)
{
    if (!bRegionReady || Id<1 || Id>Harbor::NightReturn) return;
    StartAttempt(false,1);
    Sim=Harbor::State{};
    CampaignId=Id;
    Harbor::startCampaign(Campaign,Sim,Id,Id==Harbor::Postcard && !MenuWeather ? 2 : MenuWeather,MenuTargets,0);
    WorldState=Harbor::World{};
    Harbor::initWorld(WorldState,Sim);
    BridgeState=Harbor::Bridge{};
    Harbor::initBridge(BridgeState,Sim);
    LaunchPreset=Sim.voyage;
    Checkpoint=CaptureVoyage();
    bHaveCheckpoint=true;
}

void AHarborController::CampaignStep()
{
    Harbor::playTick(Campaign,Sim,Region);
    if (CampaignId==Harbor::Postcard) return;
    if (Campaign.restore>0 && bHaveCheckpoint)
    {
        const double Count=Campaign.restores;
        Sim=Checkpoint.ship;
        WorldState=Checkpoint.life;
        Campaign=Checkpoint.play;
        Campaign.restores=Count;
        Campaign.restore=0;
        Sim.helm=0;
        NextAutoSave=Sim.time+60;
        NextGull=Sim.time;
        NextGlint=Sim.time;
        BeachUpdate=-1;
        SaveNotice=TEXT("Przywrócono punkt kontrolny");
        NoticeUntil=Sim.time+5;
        if (Count>=5) Sim.phase=Harbor::Timeout;
    }
    if (Campaign.checkpointDue>0 && !Campaign.zone && !Campaign.shoal && Sim.phase==Harbor::Sailing)
    {
        Campaign.checkpointDue=0;
        Checkpoint=CaptureVoyage();
        bHaveCheckpoint=true;
    }
    if (Sim.phase==Harbor::Complete)
    {
        const int32 Score=int32(Harbor::missionScore(Campaign,Sim,WorldState.contacts));
        ProfileBest[CampaignId]=FMath::Max(ProfileBest[CampaignId],Score);
        GConfig->SetInt(*ScoreSection(ProfileIndex),*FString::Printf(TEXT("Best%d"),CampaignId),
                        ProfileBest[CampaignId],GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
}

void AHarborController::PhotoStep(float DeltaSeconds)
{
    auto Press=[this](const FKey& Key){return WasInputKeyJustPressed(Key);};
    auto Axis=[this](const FKey& Plus,const FKey& Minus)
    {
        return double(IsInputKeyDown(Plus))-double(IsInputKeyDown(Minus));
    };
    UCameraComponent* Lens=Camera207->GetCameraComponent();
    if (!bPhoto)
    {
        bPhoto=true;
        PhotoOrigin=Camera207->GetActorLocation();
        PhotoRotation=Camera207->GetActorRotation();
        PhotoRotation.Roll=0;
        PhotoEv=0;
        PhotoFov=Lens->FieldOfView;
    }
    else if (Press(EKeys::J) || Press(EKeys::Escape))
    {
        bPhoto=false;
        Lens->PostProcessSettings.bOverride_AutoExposureBias=false;
        Present();
        return;
    }
    const double Dt=FMath::Min(.1,double(DeltaSeconds));
    PhotoRotation.Yaw+=65*Dt*Axis(EKeys::Right,EKeys::Left);
    PhotoRotation.Pitch=FMath::Clamp(PhotoRotation.Pitch+55*Dt*Axis(EKeys::Up,EKeys::Down),-87.,87.);
    const FVector Offset(Axis(EKeys::W,EKeys::S),Axis(EKeys::D,EKeys::A),Axis(EKeys::E,EKeys::Q));
    PhotoOrigin+=FRotator(0,PhotoRotation.Yaw,0).RotateVector(Offset)*Dt*(IsInputKeyDown(EKeys::LeftShift)?6400.:1200.);
    const FVector Center(Sim.x*100,Sim.y*100,0);
    PhotoOrigin=Center+(PhotoOrigin-Center).GetClampedToMaxSize(60000.);
    PhotoOrigin.Z=FMath::Clamp(PhotoOrigin.Z,100.,22000.);
    PhotoFov=FMath::Clamp(PhotoFov+float(44*Dt*Axis(EKeys::Hyphen,EKeys::Equals)),18.f,105.f);
    PhotoEv=FMath::Clamp(PhotoEv+float(Dt*Axis(EKeys::RightBracket,EKeys::LeftBracket)),-3.f,3.f);
    Lens->SetFieldOfView(PhotoFov);
    Lens->PostProcessSettings.bOverride_AutoExposureBias=true;
    Lens->PostProcessSettings.AutoExposureBias=.35f+PhotoEv;
    Camera207->SetActorLocationAndRotation(PhotoOrigin,PhotoRotation);
    if (Press(EKeys::Enter)) FScreenshotRequest::RequestScreenshot(TEXT("Swinoujscie.png"),false,true,false);
}

FString AHarborController::PortText() const
{
    const int32 Cue=Harbor::portCue(Sim,WorldState);
    const TCHAR* PL[]={TEXT("Witamy na wyspach"),TEXT("Pogoda"),TEXT("Ruch cywilny w pobliżu"),
        TEXT("Widać światła portu"),TEXT("Przed nami nabrzeża miasta"),TEXT("Witamy w domu. Rejs zakończony."),TEXT("Spokojny nasłuch nad zatoką")};
    const TCHAR* EN[]={TEXT("Welcome to the islands"),TEXT("Weather"),TEXT("Civil traffic nearby"),
        TEXT("Harbour lights in sight"),TEXT("City quays ahead"),TEXT("Welcome home. Voyage complete."),TEXT("Quiet watch over the bay")};
    if (Cue==1) return FString::Printf(TEXT("%s  %.0f km  /  %.0f m/s"),bEnglishRadio?EN[1]:PL[1],
        Harbor::visibility(Sim)/1000.,Harbor::windSpeed(Sim));
    return bEnglishRadio ? EN[Cue] : PL[Cue];
}

FString AHarborController::CampaignName(int32 Id) const
{
    const TCHAR* Titles[]={TEXT("Rejs"),TEXT("Pierwszy rejs"),TEXT("Kontakt"),TEXT("Echo"),TEXT("Indukcja"),
        TEXT("Oczyszczenie akwenu"),TEXT("Pole ćwiczebne"),TEXT("MAYDAY"),TEXT("Zasłona dymna"),
        TEXT("Sztorm"),TEXT("Swobodny rejs"),TEXT("Pocztówka ze Świnoujścia"),TEXT("Powrót do Świnoujścia")};
    return Titles[FMath::Clamp(Id,0,Harbor::NightReturn)];
}

FString AHarborController::CampaignHint() const
{
    if (Campaign.zone || Campaign.shoal)
        return FString::Printf(TEXT("%s  %.0f s"),Campaign.zone?TEXT("Granica gry · zawróć"):TEXT("Mielizna · maszyny wstecz"),
                               Campaign.zone?Campaign.zoneLeft:Campaign.shoalLeft);
    if (Sim.coastalMode==2)
        return Harbor::isNight(Sim) ? FString::Printf(TEXT("Powrót  %d/4    %.0f m    %03.0f°"),Harbor::homeGate(Sim)+1,
            Harbor::homeDistance(Sim),Harbor::homeCourse(Sim)) : FString(TEXT("Punkty są aktywne po zmroku"));
    if (Sim.coastalMode==1) return TEXT("Pocztówka ze Świnoujścia   •   J  aparat");
    if (Sim.gearType==1) return FString::Printf(TEXT("[ ] Moc %.0f/3    Temperatura %.0f %%"),Sim.power,100*Sim.heat);
    if (Sim.gearType==2) return FString::Printf(TEXT("] Impuls    Ładunek %.0f %%"),100*Sim.charge);
    if (Sim.mission==7)
    {
        const int32 I=Harbor::nearestDrop(Campaign,Sim);
        if (I>=0) return FString::Printf(TEXT("N  Opuść przy ≤3 m/s    %.0f/6    %.0f m    %03.0f°"),Campaign.placed,
            Harbor::norm2d(Campaign.dropX[I]-Harbor::pointX(Sim,-19,0),Campaign.dropY[I]-Harbor::pointY(Sim,-19,0)),
            FMath::Fmod(360.+FMath::Atan2(Campaign.dropY[I]-Sim.y,Campaign.dropX[I]-Sim.x)/Harbor::Rad,360.));
    }
    if (Sim.mission==8)
    {
        if (Campaign.stage==0) return TEXT("Ćwiczenie · nasłuch radiowy");
        if (Campaign.stage==1) return TEXT("Uraz!  1 Wezwij pomoc   2 Pogoda   3 Czekaj");
        if (Campaign.stage==2) return TEXT("Pomoc w drodze");
        if (Campaign.stage==5) return TEXT("Ewakuacja zakończona");
        return FString::Printf(TEXT("Strefa %.0f m  %03.0f°   Stabilność %.0f/60   %.0f/45 s"),
            Harbor::norm2d(Campaign.zoneX-Sim.x,Campaign.zoneY-Sim.y),
            FMath::Fmod(360.+FMath::Atan2(Campaign.zoneY-Sim.y,Campaign.zoneX-Sim.x)/Harbor::Rad,360.),
            Campaign.stability,Campaign.hoist);
    }
    if (Sim.mission==9) return FString::Printf(TEXT("4  Dym %s   Pokrycie %.0f/60 %%    %.0f/20 s"),
        Campaign.smokeOn?TEXT("wł."):TEXT("wył."),100*Campaign.coverage,Campaign.held);
    return CampaignName(CampaignId);
}
