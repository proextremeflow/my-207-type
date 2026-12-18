#include "HarborGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Misc/ConfigCacheIni.h"

void AHarborHUD::DrawHUD()
{
    Super::DrawHUD();
    const AHarborController* PC = Cast<AHarborController>(GetOwningPlayerController());
    if (!Canvas || !PC || !GEngine) return;
    const Harbor::State& S = PC->Sim;
    const float K = FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float L = (Canvas->SizeX-1280*K)*.5f;
    const float T = (Canvas->SizeY-720*K)*.5f;
    const FLinearColor Ink(.008f,.026f,.047f,.92f), Paper(.91f,.96f,.99f,1);
    const FLinearColor Gold(1,.58f,.11f,1), Mint(.18f,.95f,.71f,1);
    const auto Panel=[&](float X,float Y,float W,float H)
    {
        DrawRect(Ink,L+X*K,T+Y*K,W*K,H*K);
        DrawRect(Gold,L+X*K,T+Y*K,3*K,H*K);
    };
    const auto Label=[&](const FString& Str,float X,float Y,float Size,FLinearColor Color)
    {
        Caption(Str,X,Y,13.2f*Size,Color,Size>1.3f);
    };
    if (!PC->bShipReady)
    {
        Panel(32,32,1040,108);
        Label(TEXT("Brak modelu okrętu. Sprawdź Content/Baltic/Mesh"),54,50,1.35f,Gold);
        return;
    }
    if (PC->bMenu && (PC->bControlsPage || PC->bCalibrate)) { DrawPanels(*PC); return; }
    if (PC->bMenu)
    {
        if (PC->bAbout)
        {
            Panel(48,38,1184,644);
            FString Version,Website,Contact,English;
            GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"),TEXT("ProjectVersion"),Version,GGameIni);
            GConfig->GetString(TEXT("MY207.Credits"),TEXT("Website"),Website,GGameIni);
            GConfig->GetString(TEXT("MY207.Credits"),TEXT("Contact"),Contact,GGameIni);
            GConfig->GetString(TEXT("MY207.Credits"),TEXT("TitleEN"),English,GGameIni);
            Label(TEXT("O GRZE    /    HAURATRONS"),85,70,1.8f,Gold);
            Label(English,85,128,1.22f,Mint);
            Label(TEXT("Autor: Szymon Kowalczyk    •    wersja ")+Version,85,170,1.2f,Paper);
            Label(FString(TEXT("HAURATRONS    /    "))+(Website.IsEmpty()?TEXT("do uzupełnienia"):*Website),85,206,1.12f,Paper);
            Label(FString(TEXT("Kontakt    /    "))+(Contact.IsEmpty()?TEXT("do uzupełnienia"):*Contact),85,240,1.12f,Paper);
            Label(TEXT("Niezależna gra morska inspirowana Świnoujściem i jego tradycjami."),85,298,1.19f,Paper);
            Label(TEXT("Przedstawione jednostki, wyposażenie, wnętrza i scenariusze są autorskimi interpretacjami."),85,332,1.13f,Paper);
            Label(TEXT("Gra nie jest oficjalnym produktem Marynarki Wojennej RP ani Miasta Świnoujście"),85,366,1.13f,Paper);
            Label(TEXT("Alternatywna panorama miasta. Mapa służy wyłącznie do gry."),85,414,1.13f,Gold);
            Label(TEXT("© OpenStreetMap contributors · ODbL 1.0 · OpenFreeMap © OpenMapTiles"),85,472,1.06f,Paper);
            Label(TEXT("Inspiracje turystyczne · Visit Świnoujście    /    Źródła i licencje · SOURCES.md"),85,506,1.06f,Paper);
            Label(TEXT("Muzyka · „Ocean Music Pack” leohpaz, opengameart.org, CC BY 4.0 (zmontowana z dwóch części)"),85,574,1.06f,Paper);
            Label(TEXT("Podziękowania dla twórców otwartych map i osób testujących grę."),85,540,1.06f,Paper);
            Label(TEXT("Enter  /  Esc     Wróć"),85,615,1.2f,Mint);
            return;
        }
        DrawMenu(*PC);
        return;
    }
    if (PC->bPausedSim)
    {
        if (PC->bControlsPage || PC->bCalibrate) DrawPanels(*PC);
        else DrawMenu(*PC);
        return;
    }
    if (!PC->SaveNotice.IsEmpty() && !PC->bClean && !PC->bPhoto)
    {
        Panel(600,12,348,42);
        Label(PC->SaveNotice,610,20,.92f,Mint);
    }
    if (S.voyage) { DrawVoyage(*PC); return; }
    if (PC->bClean) return;
    Panel(18,16,334,176);
    Label(PC->bDemo?TEXT("POKAZ    /    NG"):TEXT("NG 207    /    BASEN"),35,29,1.32f,Gold);
    Label(FString::Printf(TEXT("Prędkość    %.2f w.    |    %.0f s"),Harbor::sog(S)/Harbor::Knot,S.time),35,65,1.21f,Paper);
    Label(FString::Printf(TEXT("Kąt    %+.1f°    |    Ster    %+.0f°"),S.yaw/Harbor::Rad,S.rudder/Harbor::Rad),35,94,1.21f,Paper);
    Label(FString::Printf(TEXT("L    %+.0f %%       P    %+.0f %%"),100*S.portCmd,100*S.stbdCmd),35,123,1.18f,Paper);
    EngineBars(S,366,16);
    Label(FString::Printf(TEXT("Obrót    %+.2f°/s"),S.r/Harbor::Rad),35,151,1.12f,Paper);
    Panel(954,16,308,176);
    Label(TEXT("NABRZEŻE    /    PB"),970,29,1.32f,Gold);
    Label(FString::Printf(TEXT("Dziób    %.2f m"),Harbor::bowGap(S)),970,65,1.21f,Paper);
    Label(FString::Printf(TEXT("Rufa      %.2f m"),Harbor::sternGap(S)),970,94,1.21f,Paper);
    Label(FString::Printf(TEXT("Do celu    %+.1f m"),-S.x),970,123,1.21f,Paper);
    Label(FString::Printf(TEXT("Zbliżenie    %.2f m/s"),Harbor::closing(S)),970,151,1.12f,Paper);
    if (S.phase>=Harbor::Berth || PC->bPausedSim)
    {
        const TCHAR* Reasons[]={TEXT(""),TEXT(""),TEXT("Zacumowano"),TEXT("Zbyt mocny kontakt"),
            TEXT("Poza basenem"),TEXT("Koniec czasu"),TEXT("Zerwana cuma")};
        Panel(320,248,640,211);
        Label(PC->bPausedSim?TEXT("Pauza"):Reasons[S.phase],350,270,2.15f,Gold);
        if (!PC->bPausedSim)
        {
            Label(FString::Printf(TEXT("%.1f s    |    Kontakt %.2f m/s    |    %.0f / 100"),S.time,S.worst,S.score),350,337,1.29f,Paper);
        }
        Label(PC->bPausedSim ? TEXT("P   Wznów      R   Od nowa      M   Menu") :
              TEXT("R   Nowa próba       T   Pokaz       M   Menu"),350,397,1.3f,Mint);
        return;
    }
    Panel(18,596,1244,108);
    const TCHAR* Guide[]={
        TEXT("SPACJA   Podaj cumy (dziobowa, rufowa i dwa szpringi)"),
        S.x<0 ? TEXT("Podejście  •  Wyrównaj śródokręcie z białą kreską (±4 m).") :
                TEXT("Cel za rufą  •  Wróć do białej kreski (±4 m)."),
        TEXT("Ustaw kadłub równolegle. Dopuszczalny kąt do 6°."),
        TEXT("Zbliż oba punkty cumownicze na odległość do 2,65 m."),
        TEXT("Wytrać prędkość do 0,62 w. i ogranicz obrót oraz dryf."),
        TEXT("X   Ustaw obie maszyny na zero.")};
    FString Hint=Guide[Harbor::gate(S)];
    if (S.phase==Harbor::Securing)
    {
        Hint=FString::Printf(TEXT("Cumownicy wybierają liny    %.1f / %.1f kN     |     Stabilnie %.1f / 3 s"),
            S.bowForce/1000,S.sternForce/1000,S.held);
    }
    Label(Hint,36,607,1.40f,Mint);
    Label(TEXT("Q/Z  Lewa maszyna +/−     E/C  Prawa maszyna +/−     W/S  Obie     X  Stop     A/D  Ster     Spacja  Cumy"),36,646,1.15f,Paper);
    Label(TEXT("V  Widok     P  Pauza     R  Nowa próba     T  Pokaz     M  Menu"),36,675,1.08f,Gold);
}

// Two engine telegraphs side by side: the bar is the order, the line across it is the shaft.
void AHarborHUD::EngineBars(const Harbor::State& S,float X,float Y)
{
    const float K=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float L=(Canvas->SizeX-1280*K)*.5f, T=(Canvas->SizeY-720*K)*.5f;
    auto Box=[&](float A,float B,float W,float H,FLinearColor C) { DrawRect(C,L+(X+A)*K,T+(Y+B)*K,W*K,H*K); };
    Box(0,0,128,176,FLinearColor(.008f,.026f,.047f,.85f));
    for (int32 I=0;I<2;++I)
    {
        const double Order=I ? S.stbdCmd : S.portCmd, Shaft=I ? S.stbd : S.port;
        const FLinearColor Side=I ? FLinearColor(.10f,.75f,.32f,1) : FLinearColor(.86f,.12f,.10f,1);
        const float A=22+50*I, Mid=92, Half=58;
        DrawText(I ? TEXT("P") : TEXT("L"),Side,L+(X+A+10)*K,T+(Y+7)*K,GEngine->GetMediumFont(),1.15f*K,false);
        Box(A,Mid-Half,34,2*Half,FLinearColor(.03f,.06f,.09f,1));
        const float Size=float(FMath::Abs(Order))*Half;
        Box(A,Order>0 ? Mid-Size : Mid,34,Size,Side);
        Box(A-3,Mid-1,40,2,FLinearColor(.6f,.7f,.75f,1));
        Box(A-5,Mid-float(Shaft)*Half-1.5f,44,3,FLinearColor(.95f,.97f,1,1));
        DrawText(FString::Printf(TEXT("%+.0f"),100*Order),FLinearColor(.91f,.96f,.99f,1),L+(X+A+1)*K,T+(Y+154)*K,GEngine->GetSmallFont(),1.2f*K,false);
    }
}

// Controls page and gamepad calibration, both reachable from the menu.
void AHarborHUD::DrawPanels(const AHarborController& PC)
{
    const float K=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float L=(Canvas->SizeX-1280*K)*.5f, T=(Canvas->SizeY-720*K)*.5f;
    const FLinearColor Ink(.008f,.026f,.047f,.95f), Paper(.91f,.96f,.99f,1), Gold(1,.58f,.11f,1), Mint(.18f,.95f,.71f,1);
    auto Say=[&](const FString& Str,float X,float Y,FLinearColor C,float Size=1.f)
    {
        DrawText(Str,C,L+X*K,T+Y*K,GEngine->GetMediumFont(),Size*K,false);
    };
    DrawRect(Ink,L+24*K,T+20*K,1232*K,680*K);
    if (PC.bControlsPage)
    {
        Say(TEXT("STEROWANIE     /     Esc  wróć"),48,36,Gold,1.4f);
        const TCHAR* Left[]={
            TEXT("W / S        Obie maszyny o stopień"),TEXT("Q / Z        Lewa maszyna"),TEXT("E / C        Prawa maszyna"),
            TEXT("X            Stop maszyn"),TEXT("A / D, ← →   Ster"),TEXT("V            Widok rufa / sterówka"),
            TEXT("Mysz         Widok; kółko odległość, lornetka"),TEXT("U / O / Y    Rozglądanie, na wprost (też ŚPM)"),TEXT("F            Lornetka"),TEXT("8            Kamera operatora trału"),
            TEXT("9            Czysty obraz"),TEXT("Tab / B      Mapa / radar"),TEXT("H            Tempo"),
            TEXT("K / I        UKF"),TEXT("N            Trał: wystaw / podnieś"),TEXT("G            Działko 2 × 23 mm"),
            TEXT("J / L        Obrót działka"),TEXT("Spacja / LPM Ogień"),TEXT("- / =        Pogoda słabiej / silniej"),
            TEXT(", / .        Kierunek wiatru"),TEXT("0            Pogoda losowa"),TEXT("Esc / P      Pauza i ustawienia")};
        const TCHAR* Right[]={
            TEXT("GAMEPAD"),TEXT("Lewa gałka ↔      Ster płynnie"),TEXT("Prawa gałka ↔     Rozglądanie, obrót działka"),
            TEXT("Krzyżak ↑ / ↓     Obie maszyny"),TEXT("  + LB / RB       Lewa / prawa maszyna"),TEXT("Krzyżak ← / →     Operator / widok"),
            TEXT("LT + krzyżak ← →  Pogoda"),TEXT("RT + krzyżak ← →  Wiatr"),TEXT("A                 Ogień / cumy"),
            TEXT("B                 Stop, w pauzie wznów"),TEXT("X                 Trał"),TEXT("Y                 Działko, w pauzie restart"),
            TEXT("L3 / R3           Lornetka / na wprost"),TEXT("View / Menu       Mapa / pauza")};
        for (int32 I=0;I<int32(UE_ARRAY_COUNT(Left));++I) Say(Left[I],52,84+27*I,Paper,1.02f);
        for (int32 I=0;I<int32(UE_ARRAY_COUNT(Right));++I) Say(Right[I],680,84+28*I,I ? Paper : Gold,1.02f);
        Say(TEXT("Pocztówka i nocny rejs"),680,486,Gold,1.1f);
        Say(TEXT("Ins  Pora roku    PgUp/Dn  Czas    End  Mgła"),680,516,Paper);
        Say(TEXT("J  Aparat     WASD  Ruch     Q/E  Wysokość"),680,546,Paper);
        Say(TEXT("Strzałki  Obrót     −/=  Kąt     [ ]  Ekspozycja"),680,576,Paper);
        Say(TEXT("Enter  Zapis PNG     J  Wróć     L  VTS PL/EN"),680,606,Paper);
        Say(TEXT("F9  Zapisz rejs     7  Spacer po pokładzie"),680,636,Paper);
        return;
    }
    Say(TEXT("GAMEPAD     /     Esc  wróć"),48,36,Gold,1.4f);
    Say(TEXT("Tab  oś     ← →  martwa strefa     ↑ ↓  czułość     I  odwrócenie"),48,80,Mint,1.1f);
    const TCHAR* Names[]={TEXT("Ster: lewa gałka ↔"),TEXT("Rozglądanie i działko: prawa gałka ↔")};
    for (int32 I=0;I<2;++I)
    {
        const float Y=150+190*I;
        const FHarborPadAxis& A=PC.PadAxis[I];
        Say(FString::Printf(TEXT("%s %s"),I==PC.CalibrateAxis ? TEXT("▶") : TEXT(" "),Names[I]),48,Y,I==PC.CalibrateAxis ? Gold : Paper,1.25f);
        Say(FString::Printf(TEXT("Martwa strefa %.2f     Czułość %.2f     %s"),A.Dead,A.Gain,A.bInvert ? TEXT("Odwrócona") : TEXT("Normalna")),70,Y+38,Paper,1.1f);
        DrawRect(FLinearColor(.16f,.26f,.3f,1),L+70*K,T+(Y+80)*K,600*K,12*K);
        DrawRect(Gold,L+(370+300*FMath::Clamp(PC.PadRaw[I],-1.f,1.f))*K-3*K,T+(Y+76)*K,6*K,20*K);
        DrawRect(Mint,L+(370+300*PC.Shape(PC.PadRaw[I],A))*K-3*K,T+(Y+98)*K,6*K,20*K);
    }
    Say(TEXT("Złoty znacznik: surowe wychylenie. Zielony: wartość po kalibracji. Zapis w GameUserSettings.ini."),48,560,Paper,1.f);
}
