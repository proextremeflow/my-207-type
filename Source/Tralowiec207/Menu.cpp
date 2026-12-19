#include "HarborGame.h"
#include "UnrealClient.h"
#include "AudioDevice.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"

#ifndef TRALOWIEC_BUILD_VERSION
#define TRALOWIEC_BUILD_VERSION "dev"
#endif
#ifndef TRALOWIEC_GIT_COMMIT
#define TRALOWIEC_GIT_COMMIT "unknown"
#endif

// One list drives the main menu, the pause screen and the settings. Mouse, keyboard and gamepad
// use the same rows, so nothing is reachable from one device only. Old shortcuts keep working.
namespace
{
enum EEntry : int32
{
    Entry_Continue=1, Entry_Load, Entry_Postcard, Entry_Night, Entry_Campaign, Entry_Free, Entry_Missions,
    Entry_Docking, Entry_Demo, Entry_Settings, Entry_Controls, Entry_About, Entry_Quit, Entry_Back,
    Entry_Resume, Entry_Save, Entry_Restart, Entry_Home,
    Entry_Weather, Entry_Targets, Entry_Wind,
    Entry_Quality, Entry_Window, Entry_Size, Entry_Scale, Entry_VSync, Entry_Limit, Entry_Fov, Entry_Motion,
    Entry_Volume, Entry_Radio, Entry_Pad, Entry_Profile, Entry_Town, Entry_Mouse, Entry_MouseY,
    Entry_Place=100, Entry_Mission=200, Entry_Story=300
};
constexpr float RowLeft=49, RowWidth=412, ValueLeft=268;
const int32 Scales[]={0,50,58,67,77,87,100};
const float Limits[]={0,30,60,90,120,144,165};

template<int32 N,typename T> int32 Cycle(const T (&List)[N],T Now,int32 Step)
{
    int32 At=0;
    for (int32 I=0;I<N;++I) if (List[I]==Now) At=I;
    return (At+Step+N)%N;
}

// Resolutions of the display, without duplicates for the refresh rates.
TArray<FIntPoint> ScreenSizes()
{
    TArray<FIntPoint> Sizes;
    UKismetSystemLibrary::GetSupportedFullscreenResolutions(Sizes);
    Sizes.RemoveAll([](const FIntPoint& S){ return S.X<1280 || S.Y<720; });
    if (Sizes.IsEmpty()) Sizes={{1280,720},{1600,900},{1920,1080},{2560,1440},{3840,2160}};
    return Sizes;
}
}

float FHarborMenuRow::Top(int32 Page,int32 Index)
{
    return Page==MenuHome ? 213.f+30.f*Index : 214.f+31.f*Index;
}

TArray<FHarborMenuRow> AHarborController::MenuRows() const
{
    TArray<FHarborMenuRow> Rows;
    auto Add=[&](int32 Id,const FString& Text,const TCHAR* Hint=TEXT(""),FKey Key=EKeys::Invalid)
    {
        FHarborMenuRow& R=Rows.AddDefaulted_GetRef();
        R.Id=Id; R.Text=Text; R.Hint=Hint; R.Key=Key;
    };
    auto Set=[&](int32 Id,const TCHAR* Text,const FString& Value)
    {
        FHarborMenuRow& R=Rows.AddDefaulted_GetRef();
        R.Id=Id; R.Text=Text; R.Value=Value; R.bValue=true;
    };
    const FString Weather=FString::Printf(TEXT("%d B"),MenuWeather);
    switch (MenuPage)
    {
    case MenuHome:
        Add(Entry_Continue,TEXT("Kontynuuj"),TEXT("U"));
        Add(Entry_Town,TEXT("Świnoujście, Stawa Młyny"),TEXT("1"));
        Add(Entry_Postcard,TEXT("Pocztówka z wybrzeża"),TEXT("P"));
        Add(Entry_Night,TEXT("Powrót o 23.00"),TEXT("H"));
        Add(Entry_Campaign,TEXT("Kampania"),TEXT("A"));
        Add(Entry_Missions,TEXT("Misje"),TEXT("F1–F6"));
        Add(Entry_Free,TEXT("Rejs swobodny"),TEXT("1–7"));
        Add(Entry_Docking,TEXT("Cumowanie"),TEXT("R"));
        Add(Entry_Demo,TEXT("Pokaz manewru"),TEXT("T"));
        Add(Entry_Load,TEXT("Wczytaj zapis"),TEXT("L"));
        Add(Entry_Settings,TEXT("Ustawienia"),TEXT("F2"));
        Rows.Last().Hint=TEXT("");
        Add(Entry_Controls,TEXT("Sterowanie"),TEXT("C"));
        Add(Entry_About,TEXT("O grze"),TEXT("O"));
        Add(Entry_Quit,TEXT("Wyjście"),TEXT(""));
        break;
    case MenuPause:
        Add(Entry_Resume,TEXT("Wznów"),TEXT("P"),EKeys::P);
        if (Sim.voyage) Add(Entry_Save,TEXT("Zapisz rejs"),TEXT("F9"),EKeys::F9);
        Add(Entry_Settings,TEXT("Ustawienia"));
        Add(Entry_Controls,TEXT("Sterowanie"),TEXT("C"),EKeys::C);
        Add(Entry_Restart,TEXT("Od nowa"),TEXT("R"),EKeys::R);
        Add(Entry_Home,TEXT("Menu główne"),TEXT("M"),EKeys::M);
        break;
    case MenuFree:
    {
        const TCHAR* Names[]={TEXT("Stawa Młyny"),TEXT("Port"),TEXT("Kanał"),TEXT("Tarcze"),TEXT("Plaża"),TEXT("Międzyzdroje"),TEXT("Zatoka")};
        const TCHAR* Keys[]={TEXT("1"),TEXT("2"),TEXT("3"),TEXT("4"),TEXT("5"),TEXT("6"),TEXT("7")};
        for (int32 I=0;I<7;++I) Add(Entry_Place+I,Names[I],Keys[I]);
        Set(Entry_Weather,TEXT("Siła wiatru"),Weather);
        Add(Entry_Back,TEXT("Wróć"));
        break;
    }
    case MenuMissions:
    {
        const TCHAR* Names[]={TEXT("Wybrzeże"),TEXT("Pogarszająca się pogoda"),TEXT("Trałowanie, spokojnie"),
            TEXT("Trałowanie, sztorm"),TEXT("Ćwiczenie łączone"),TEXT("Piaskownica")};
        const TCHAR* Keys[]={TEXT("F1"),TEXT("F2"),TEXT("F3"),TEXT("F4"),TEXT("F5"),TEXT("F6")};
        for (int32 I=0;I<6;++I) Add(Entry_Mission+I,Names[I],Keys[I]);
        Set(Entry_Weather,TEXT("Siła wiatru"),Weather);
        Set(Entry_Targets,TEXT("Liczba celów"),FString::FromInt(MenuTargets));
        Add(Entry_Back,TEXT("Wróć"));
        break;
    }
    case MenuCampaign:
        for (int32 I=1;I<=Harbor::Missions;++I)
        {
            Add(Entry_Story+I,FString::Printf(TEXT("%02d   %s"),I,*CampaignName(I)));
            if (ProfileBest[I]) Rows.Last().Value=FString::Printf(TEXT("%d pkt"),ProfileBest[I]);
        }
        Set(Entry_Profile,TEXT("Profil gracza"),FString::Printf(TEXT("%d / 3"),ProfileIndex));
        Add(Entry_Back,TEXT("Wróć"));
        break;
    case MenuSettings:
    {
        const TCHAR* Quality[]={TEXT("Niska"),TEXT("Średnia"),TEXT("Wysoka"),TEXT("Epicka")};
        const UGameUserSettings* G=GEngine ? GEngine->GetGameUserSettings() : nullptr;
        Set(Entry_Quality,TEXT("Jakość obrazu"),bAutoQuality ? FString::Printf(TEXT("Auto: %s"),*FString(Quality[QualityLevel]).ToLower()) : FString(Quality[QualityLevel]));
        if (G)
        {
            const TCHAR* Modes[]={TEXT("Pełny ekran"),TEXT("Bez ramki"),TEXT("Okno")};
            Set(Entry_Window,TEXT("Tryb obrazu"),Modes[FMath::Clamp(int32(G->GetFullscreenMode()),0,2)]);
            const FIntPoint P=G->GetScreenResolution();
            Set(Entry_Size,TEXT("Rozdzielczość"),G->GetFullscreenMode()==EWindowMode::WindowedFullscreen ?
                FString(TEXT("Pulpit")) : FString::Printf(TEXT("%d × %d"),P.X,P.Y));
            Set(Entry_Scale,TEXT("Skala renderowania"),RenderScale ? FString::Printf(TEXT("%d %%"),RenderScale) : FString(TEXT("Auto")));
            Set(Entry_VSync,TEXT("Synchronizacja pionowa"),G->IsVSyncEnabled() ? TEXT("Tak") : TEXT("Nie"));
            const float Limit=G->GetFrameRateLimit();
            Set(Entry_Limit,TEXT("Limit klatek"),Limit>0 ? FString::Printf(TEXT("%.0f"),Limit) : FString(TEXT("Brak")));
        }
        Set(Entry_Fov,TEXT("Pole widzenia"),FieldAdd ? FString::Printf(TEXT("+%d°"),FieldAdd) : FString(TEXT("Standard")));
        Set(Entry_Motion,TEXT("Ruch kamery"),FString::Printf(TEXT("%d %%"),CameraMotion));
        Set(Entry_Volume,TEXT("Głośność"),FString::Printf(TEXT("%d %%"),Volume));
        Set(Entry_Radio,TEXT("Język UKF"),bEnglishRadio ? TEXT("English") : TEXT("Polski"));
        Set(Entry_Mouse,TEXT("Czułość myszy"),FString::Printf(TEXT("%d %%"),MouseRate));
        Set(Entry_MouseY,TEXT("Mysz w pionie"),bMouseInvert ? TEXT("Odwrócona") : TEXT("Normalna"));
        Add(Entry_Pad,TEXT("Kalibracja gamepada"),TEXT("F10"));
        Add(Entry_Back,TEXT("Wróć"));
        break;
    }
    default: break;
    }
    return Rows;
}

void AHarborController::OpenMenu(int32 Page)
{
    MenuPage=Page;
    MenuCursor=0;
}

void AHarborController::ApplyVideo()
{
    UGameUserSettings* G=GEngine ? GEngine->GetGameUserSettings() : nullptr;
    if (G && RenderScale)
    {
        G->SetResolutionScaleValueEx(float(RenderScale));
        G->ApplyNonResolutionSettings();
    }
    if (auto Device=GetWorld()->GetAudioDevice()) Device->SetTransientPrimaryVolume(Volume*.01f);
}

void AHarborController::MenuAdjust(int32 Id,int32 Step)
{
    UGameUserSettings* G=GEngine ? GEngine->GetGameUserSettings() : nullptr;
    bool bScreen=false;
    switch (Id)
    {
    case Entry_Weather: MenuWeather=(MenuWeather+Step+11)%11; return;
    case Entry_Targets: MenuTargets=(MenuTargets+Step+Harbor::MaxTargets+1)%(Harbor::MaxTargets+1); return;
    case Entry_Profile: SelectProfile((ProfileIndex-1+Step+3)%3+1); return;
    case Entry_Quality:
    {
        const int32 Now=((bAutoQuality ? 0 : QualityLevel+1)+Step+5)%5;
        bAutoQuality=Now==0;
        if (Now) QualityLevel=Now-1;
        ApplyQuality();
        break;
    }
    case Entry_Window: if (G) G->SetFullscreenMode(EWindowMode::Type((int32(G->GetFullscreenMode())+Step+3)%3)); bScreen=true; break;
    case Entry_Size:
        if (G && G->GetFullscreenMode()!=EWindowMode::WindowedFullscreen)
        {
            const TArray<FIntPoint> Sizes=ScreenSizes();
            const int32 At=FMath::Max(0,Sizes.IndexOfByKey(G->GetScreenResolution()));
            G->SetScreenResolution(Sizes[(At+Step+Sizes.Num())%Sizes.Num()]);
            bScreen=true;
        }
        break;
    case Entry_Scale:
        RenderScale=Scales[Cycle(Scales,RenderScale,Step)];
        if (!RenderScale) ApplyQuality();
        break;
    case Entry_VSync: if (G) G->SetVSyncEnabled(!G->IsVSyncEnabled()); bScreen=true; break;
    case Entry_Limit: if (G) G->SetFrameRateLimit(Limits[Cycle(Limits,G->GetFrameRateLimit(),Step)]); bScreen=true; break;
    case Entry_Fov: FieldAdd=(FieldAdd/5+Step+6)%6*5; break;
    case Entry_Motion: CameraMotion=(CameraMotion/25+Step+5)%5*25; break;
    case Entry_Volume: Volume=FMath::Clamp(Volume+10*Step,0,100); break;
    case Entry_Radio: bEnglishRadio=!bEnglishRadio; break;
    case Entry_Mouse: MouseRate=FMath::Clamp(MouseRate+20*Step,20,300); break;
    case Entry_MouseY: bMouseInvert=!bMouseInvert; break;
    default: return;
    }
    if (bScreen && G) { G->ApplySettings(false); G->SaveSettings(); }
    ApplyVideo();
    SaveSettings();
}

void AHarborController::MenuAccept(int32 Id)
{
    if (Id>Entry_Story && Id<=Entry_Story+Harbor::Missions) { SelectedCampaign=Id-Entry_Story; StartCampaign(SelectedCampaign); return; }
    if (Id>=Entry_Mission && Id<Entry_Mission+6) { StartMission(Id-Entry_Mission+1,Id==Entry_Mission+5 ? 7 : 0); return; }
    if (Id>=Entry_Place && Id<Entry_Place+7) { StartAttempt(false,Id-Entry_Place+1); return; }
    switch (Id)
    {
    case Entry_Continue: LoadVoyage(true); break;
    case Entry_Load: LoadVoyage(false); break;
    case Entry_Town: StartAttempt(false,1); break;
    case Entry_Postcard: StartCampaign(Harbor::Postcard); break;
    case Entry_Night: StartCampaign(Harbor::NightReturn); break;
    case Entry_Campaign: OpenMenu(MenuCampaign); break;
    case Entry_Free: OpenMenu(MenuFree); break;
    case Entry_Missions: OpenMenu(MenuMissions); break;
    case Entry_Docking: StartAttempt(false,0); break;
    case Entry_Demo: StartAttempt(true); break;
    case Entry_Settings: OpenMenu(MenuSettings); break;
    case Entry_Controls: bControlsPage=true; break;
    case Entry_Pad: bCalibrate=true; break;
    case Entry_About: bAbout=true; break;
    case Entry_Quit: FPlatformMisc::RequestExit(false); break;
    case Entry_Back: MenuBack(); break;
    case Entry_Resume: bPausedSim=false; break;
    case Entry_Save: SaveVoyage(false); break;
    case Entry_Restart: RestartAttempt(); break;
    case Entry_Home: LeaveToMenu(); break;
    default: MenuAdjust(Id,1);
    }
}

void AHarborController::MenuBack()
{
    if (bAbout || bControlsPage || bCalibrate) { bAbout=bControlsPage=bCalibrate=false; return; }
    if (MenuPage==MenuPause) { bPausedSim=false; return; }
    if (MenuPage==MenuHome) { MenuCursor=MenuRows().Num()-1; return; }    // Esc points at Wyjście, Enter confirms
    OpenMenu(bMenu ? MenuHome : MenuPause);
}

void AHarborController::RestartAttempt()
{
    if (CampaignId) StartCampaign(CampaignId);
    else if (LaunchMission) StartMission(LaunchMission,LaunchPreset);
    else StartAttempt(false,Sim.voyage);
}

void AHarborController::LeaveToMenu()
{
    if (!bMenu && !bDemo && Sim.phase<Harbor::Berth) SaveVoyage(true);
    bMenu=true;
    bPausedSim=bAbout=bControlsPage=bCalibrate=false;
    CampaignId=0;
    MenuScene();
    OpenMenu(MenuHome);
    MenuCursor=1;
}

// Returns true when the menu used the input of this frame.
bool AHarborController::MenuStep(float DeltaSeconds)
{
    const bool bOpen=bMenu || bPausedSim;
    if (bShowMouseCursor!=bOpen)
    {
        bShowMouseCursor=bOpen;
        if (bOpen)
        {
            FInputModeGameAndUI Mode;
            Mode.SetHideCursorDuringCapture(false);
            SetInputMode(Mode);
        }
        else SetInputMode(FInputModeGameOnly());
    }
    if (!bOpen) return false;
    if (!bMenu && MenuPage!=MenuPause && MenuPage!=MenuSettings) OpenMenu(MenuPause);
    if (bMenu && MenuPage==MenuPause) OpenMenu(MenuHome);
    auto Pressed=[this](const FKey& Key){ return WasInputKeyJustPressed(Key); };
    const bool bClick=Pressed(EKeys::LeftMouseButton);
    const bool bBack=Pressed(EKeys::Escape) || Pressed(EKeys::Gamepad_FaceButton_Right) || Pressed(EKeys::RightMouseButton) ||
        (!bMenu && Pressed(EKeys::Gamepad_Special_Right));
    if (bAbout || bControlsPage || bCalibrate)
    {
        const bool bEnter=Pressed(EKeys::Enter) || Pressed(EKeys::Gamepad_FaceButton_Bottom);
        if (bBack || bClick || (bEnter && !bCalibrate) || (bAbout && Pressed(EKeys::O)) || (!bMenu && Pressed(EKeys::C))) { MenuBack(); return true; }
        return false;
    }
    if (bBack) { MenuBack(); return true; }
    const TArray<FHarborMenuRow> Rows=MenuRows();
    if (Rows.IsEmpty()) return false;
    MenuCursor=FMath::Clamp(MenuCursor,0,Rows.Num()-1);

    // The stick and held keys repeat after a short delay.
    const float StickX=GetInputAnalogKeyState(EKeys::Gamepad_LeftX), StickY=GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    auto Held=[this](const FKey& Key){ return IsInputKeyDown(Key); };
    const int32 Down=int32(Held(EKeys::Down) || Held(EKeys::Gamepad_DPad_Down) || StickY<-.55f)
                    -int32(Held(EKeys::Up) || Held(EKeys::Gamepad_DPad_Up) || StickY>.55f);
    const int32 Side=Down ? 0 : int32(Held(EKeys::Right) || Held(EKeys::Gamepad_DPad_Right) || StickX>.55f)
                               -int32(Held(EKeys::Left) || Held(EKeys::Gamepad_DPad_Left) || StickX<-.55f);
    const FIntPoint Move(Side,Down);
    bool bMove=false;
    if (Move!=MenuHeld) { MenuHeld=Move; MenuRepeat=.38f; bMove=true; }
    else if ((MenuRepeat-=FMath::Min(DeltaSeconds,.04f))<0) { MenuRepeat=.09f; bMove=true; }     // a hitch is not a held key
    if (bMove && Down) MenuCursor=(MenuCursor+Down+Rows.Num())%Rows.Num();
    if (bMove && Side && Rows[MenuCursor].bValue) { MenuAdjust(Rows[MenuCursor].Id,Side); return true; }

    float MouseX=0,MouseY=0;
    int32 Wide=0,High=0;
    GetViewportSize(Wide,High);
    const bool bMouse=TestFrame>=0 ? TestMouse.X>=0 : GetMousePosition(MouseX,MouseY);
    if (TestFrame>=0) { MouseX=TestMouse.X; MouseY=TestMouse.Y; }
    if (High>0 && bMouse)
    {
        const float K=FMath::Min(Wide/1280.f,High/720.f);
        const FVector2D At((MouseX-.5f*Wide)/K+640,(MouseY-.5f*High)/K+360);
        int32 Over=-1;
        for (int32 I=0;I<Rows.Num();++I)
        {
            const float Y=FHarborMenuRow::Top(MenuPage,I);
            if (At.X>=RowLeft && At.X<RowLeft+RowWidth && At.Y>=Y && At.Y<Y+30) Over=I;
        }
        const FVector2D Raw(MouseX,MouseY);
        if (Over>=0 && (bClick || FVector2D::Distance(Raw,MenuMouse)>2)) MenuCursor=Over;
        MenuMouse=Raw;
        if (bClick && Over>=0)
        {
            if (Rows[Over].bValue) MenuAdjust(Rows[Over].Id,At.X<.5f*(ValueLeft+RowLeft+RowWidth) && At.X>ValueLeft ? -1 : 1);
            else MenuAccept(Rows[Over].Id);
            return true;
        }
    }
    if (Pressed(EKeys::Enter) || Pressed(EKeys::Gamepad_FaceButton_Bottom)) { MenuAccept(Rows[MenuCursor].Id); return true; }
    for (const FHarborMenuRow& R : Rows) if (R.Key.IsValid() && Pressed(R.Key)) { MenuAccept(R.Id); return true; }
    return false;
}

// Scripted runs must not react to a gamepad that the person uses in another program.
bool AHarborController::InputKey(const FInputKeyEventArgs& Params)
{
    const bool bScripted=TestFrame>=0 || ReviewIndex>=0 || CityShot>=0 || bPerfRun;
    return bScripted && !bInjecting ? true : Super::InputKey(Params);
}

// -MenuTest: presses real keys, pad buttons and the mouse through the player input and checks the
// state after each one. Results go to the log as MENU PASS / MENU FAIL.
void AHarborController::MenuTestStep()
{
    struct FStep { const TCHAR* Name; FKey Key; TFunction<bool()> Check; int32 Row=-1; };
    static TArray<FStep> Steps;
    if (Steps.IsEmpty())
    {
        auto Page=[this](int32 P){ return [this,P]{ return (bMenu || bPausedSim) && MenuPage==P; }; };
        Steps={
            {TEXT("start w menu głównym"),EKeys::Invalid,Page(MenuHome)},
            {TEXT("strzałka w dół zmienia wiersz"),EKeys::Down,[this]{ return MenuCursor==2; }},
            {TEXT("krzyżak w górę zmienia wiersz"),EKeys::Gamepad_DPad_Up,[this]{ return MenuCursor==1; }},
            {TEXT("A otwiera kampanię"),EKeys::A,Page(MenuCampaign)},
            {TEXT("Esc wraca"),EKeys::Escape,Page(MenuHome)},
            {TEXT("mysz otwiera ustawienia"),EKeys::LeftMouseButton,Page(MenuSettings),10},
            {TEXT("strzałka zmienia wartość"),EKeys::Left,[this]{ return Volume==90; },8},
            {TEXT("krzyżak przywraca wartość"),EKeys::Gamepad_DPad_Right,[this]{ return Volume==100; },8},
            {TEXT("B na padzie wraca"),EKeys::Gamepad_FaceButton_Right,Page(MenuHome)},
            {TEXT("O otwiera informacje"),EKeys::O,[this]{ return bAbout; }},
            {TEXT("Enter je zamyka"),EKeys::Enter,[this]{ return !bAbout && bMenu; }},
            {TEXT("R zaczyna cumowanie"),EKeys::R,[this]{ return !bMenu && !Sim.voyage; }},
            {TEXT("Esc zatrzymuje grę"),EKeys::Escape,Page(MenuPause)},
            {TEXT("Enter wznawia grę"),EKeys::Enter,[this]{ return !bMenu && !bPausedSim; }},
            {TEXT("przycisk Menu na padzie zatrzymuje"),EKeys::Gamepad_Special_Right,Page(MenuPause)},
            {TEXT("przycisk Menu na padzie wznawia"),EKeys::Gamepad_Special_Right,[this]{ return !bMenu && !bPausedSim; }},
            {TEXT("P zatrzymuje"),EKeys::P,Page(MenuPause)},
            {TEXT("M wraca do menu"),EKeys::M,Page(MenuHome)},
            {TEXT("1 zaczyna rejs przy Stawie Młyny"),EKeys::One,[this]{ return !bMenu && Sim.voyage==1 && !bShowMouseCursor; }},
            {TEXT("kółko myszy przybliża kamerę"),EKeys::MouseScrollUp,[this]{ return ChaseZoom<.95; }},
            {TEXT("środkowy przycisk patrzy na wprost"),EKeys::MiddleMouseButton,[this]{ return LookYaw==0; }},
            {TEXT("Esc zatrzymuje ten rejs"),EKeys::Escape,Page(MenuPause)},
            {TEXT("M wraca do menu z miasta"),EKeys::M,Page(MenuHome)},
            {TEXT("2 zaczyna rejs w porcie"),EKeys::Two,[this]{ return !bMenu && Sim.voyage==2; }},
            {TEXT("Esc zatrzymuje rejs"),EKeys::Escape,Page(MenuPause)},
            {TEXT("C pokazuje sterowanie"),EKeys::C,[this]{ return bControlsPage && bPausedSim; }},
            {TEXT("Esc zamyka sterowanie"),EKeys::Escape,[this]{ return !bControlsPage && bPausedSim; }},
            {TEXT("B na padzie wznawia rejs"),EKeys::Gamepad_FaceButton_Right,[this]{ return !bPausedSim && !bMenu; }}};
    }
    auto Press=[this](const FKey& Key,EInputEvent Event)
    {
        FInputKeyEventArgs Args;
        Args.Key=Key; Args.Event=Event; Args.AmountDepressed=Event==IE_Pressed ? 1.f : 0.f;
        Args.InputDevice=IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
        bInjecting=true;
        InputKey(Args);
        bInjecting=false;
    };
    if (++TestFrame<40) return;
    const int32 Index=(TestFrame-40)/8, Phase=(TestFrame-40)%8;
    if (Index>=Steps.Num())
    {
        UE_LOG(LogTemp,Display,TEXT("MENU RESULT %d / %d"),TestPassed,Steps.Num());
        FPlatformMisc::RequestExitWithStatus(false,TestPassed==Steps.Num() ? 0 : 1);
        return;
    }
    const FStep& S=Steps[Index];
    if (Phase==0 && S.Row>=0)
    {
        int32 W=0,H=0;
        GetViewportSize(W,H);
        const float K=FMath::Min(W/1280.f,H/720.f);
        TestMouse=FVector2D(.5f*W+(150-640)*K,.5f*H+(FHarborMenuRow::Top(MenuPage,S.Row)+14-360)*K);
        if (MenuPage==MenuSettings) MenuCursor=S.Row;
    }
    if (S.Key.IsValid() && Phase==3) Press(S.Key,IE_Pressed);
    if (S.Key.IsValid() && Phase==5) Press(S.Key,IE_Released);
    if (Phase==7)
    {
        // Pictures of the game screens with their instruments.
        if (Index==13 || Index==19 || Index==23 || Index==25) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Menu_%02d.png"),Index),true,false,false);
        const bool bOk=S.Check();
        TestPassed+=bOk;
        UE_LOG(LogTemp,Display,TEXT("MENU %s %s  (page %d row %d volume %d)"),bOk ? TEXT("PASS") : TEXT("FAIL"),S.Name,MenuPage,MenuCursor,Volume);
    }
}

void AHarborHUD::DrawMenu(const AHarborController& PC)
{
    const FLinearColor Salt(.94f,.97f,.97f),SlateBlue(.54f,.69f,.75f),Brass(1,.59f,.16f);
    const FLinearColor Navy(.0035f,.014f,.025f,.84f);
    const float K=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float L=Canvas->SizeX*.5f-640*K,T=Canvas->SizeY*.5f-360*K;
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C) { DrawRect(C,L+X*K,T+Y*K,W*K,H*K); };
    const bool bHome=PC.MenuPage==MenuHome;
    // Soft shade under the column. The ship stays visible on the right.
    if (L>0) DrawRect(Navy,0,0,L,Canvas->SizeY);
    for (int32 I=0;I<320;++I)
    {
        const float A=1.f-FMath::SmoothStep(130.f,318.f,float(I));
        DrawRect(FLinearColor(.003f,.010f,.021f,(PC.bMenu ? .92f : .95f)*A),L+2*I*K,0,2.f*K,Canvas->SizeY);
    }
    for (int32 I=0;I<3;++I) Box(51,48+6*I,28-6*I,2.6f,Brass);
    Caption(TEXT("H A U R A T R O N S"),94,45,14,Salt,true);
    if (bHome)
    {
        Caption(TEXT("TRAŁOWIEC"),48,82,51,Salt,true);
        Caption(TEXT("Ś W I N O U J Ś C I E"),52,145,21,Brass,true);
        Caption(TEXT("DZIERZGOŃ   /   647"),53,186,13,SlateBlue,true);
    }
    else
    {
        const TCHAR* Titles[]={TEXT(""),TEXT("Pauza"),TEXT("Rejs swobodny"),TEXT("Misje"),TEXT("Kampania"),TEXT("Ustawienia")};
        Caption(Titles[FMath::Clamp(PC.MenuPage,0,5)],48,100,40,Salt,true);
        const TCHAR* Notes[]={TEXT(""),TEXT("Symulacja stoi. Zapis powstaje też automatycznie co minutę."),
            TEXT("Wybierz miejsce startu"),TEXT("Ćwiczenia fikcyjne"),TEXT("Ćwiczenia fikcyjne, wynik na profil"),TEXT("Zmiany działają od razu")};
        Caption(Notes[FMath::Clamp(PC.MenuPage,0,5)],52,162,13,SlateBlue);
    }
    const TArray<FHarborMenuRow> Rows=PC.MenuRows();
    for (int32 I=0;I<Rows.Num();++I)
    {
        const FHarborMenuRow& R=Rows[I];
        const float Y=FHarborMenuRow::Top(PC.MenuPage,I);
        const bool bOn=I==PC.MenuCursor;
        if (bOn)
        {
            Box(RowLeft,Y,RowWidth,29,FLinearColor(.026f,.085f,.108f,.90f));
            Box(RowLeft,Y,3,29,Brass);
        }
        Caption(R.Text,64,Y+4,16.5f,bOn ? Salt : FLinearColor(.80f,.86f,.88f),bOn);
        if (R.bValue)
        {
            Caption(TEXT("‹"),ValueLeft,Y+3,18,bOn ? Brass : SlateBlue,true);
            Caption(R.Value,ValueLeft+20,Y+5,14.5f,bOn ? Salt : SlateBlue,bOn);
            Caption(TEXT("›"),RowLeft+RowWidth-18,Y+3,18,bOn ? Brass : SlateBlue,true);
        }
        else if (!R.Value.IsEmpty()) Caption(R.Value,ValueLeft+110,Y+5,14,Brass,true);
        else if (!R.Hint.IsEmpty()) Caption(R.Hint,RowLeft+RowWidth-52,Y+6,12.5f,SlateBlue);
    }
    if (!PC.bRegionReady && bHome) Caption(TEXT("BRAK DANYCH AKWENU"),255,186,13,Brass,true);
    if (!PC.SaveNotice.IsEmpty()) Caption(PC.SaveNotice,53,643,13,Brass);
    Caption(TEXT("↑ ↓  wybór     ← →  zmiana     Enter / A  zatwierdź     Esc / B  wróć"),53,662,11.5f,SlateBlue);
    if (PC.bMenu) Caption(TEXT("Mapa do gry     /     OpenFreeMap © OpenMapTiles    ·    © OpenStreetMap contributors    ·    ODbL 1.0"),53,686,11,SlateBlue);
    if (bHome)
    {
        const FString BuildLabel = FString::Printf(
            TEXT("v%s / commit %s"),
            UTF8_TO_TCHAR(TRALOWIEC_BUILD_VERSION),
            UTF8_TO_TCHAR(TRALOWIEC_GIT_COMMIT));
        Caption(BuildLabel,846,664,10,SlateBlue);
        Caption(TEXT("SZYMON KOWALCZYK   /   207P"),1046,686,11,SlateBlue,true);
    }
}
