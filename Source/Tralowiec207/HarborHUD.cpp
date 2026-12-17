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
        DrawText(Str,Color,L+X*K,T+Y*K,GEngine->GetMediumFont(),Size*K,false);
    };
    if (!PC->bShipReady)
    {
        Panel(32,32,1040,108);
        Label(TEXT("Brak siatki kadłuba. Sprawdź Content/Data/Gardno.ship"),54,50,1.35f,Gold);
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
            Label(TEXT("Podziękowania dla twórców otwartych map i osób testujących grę."),85,540,1.06f,Paper);
            Label(TEXT("O   /   Enter     Powrót"),85,615,1.2f,Mint);
            return;
        }
        if (PC->bCampaignMenu)
        {
            Panel(45,34,950,650);
            Label(TEXT("KAMPANIA   /   ĆWICZENIA FIKCYJNE"),78,68,1.6f,Gold);
            for (int32 Id=1;Id<=Harbor::Missions;++Id)
            {
                const bool bSelected=PC->SelectedCampaign==Id;
                const float Y=135+46*(Id-1);
                if (bSelected) DrawRect(FLinearColor(.04f,.22f,.26f,1),L+70*K,T+(Y-6)*K,855*K,39*K);
                Label(FString::Printf(TEXT("%02d    %s"),Id,*PC->CampaignName(Id)),92,Y,1.26f,bSelected?Mint:Paper);
                if (PC->ProfileBest[Id]) Label(FString::Printf(TEXT("%d pkt"),PC->ProfileBest[Id]),728,Y,1.15f,Gold);
            }
            Label(TEXT("↑ ↓  Wybór      Enter  Start      A  Wróć"),82,612,1.27f,Mint);
            return;
        }
        Panel(30,26,748,666);
        Label(TEXT("HAURATRONS    /    Autor: Szymon Kowalczyk"),55,48,1.13f,Gold);
        Label(TEXT("TRAŁOWIEC: ŚWINOUJŚCIE"),54,82,2.1f,Paper);
        Label(TEXT("NOWA GENERACJA"),56,132,1.45f,Gold);
        Label(TEXT("Fikcyjna modernizacja   •   Mapa wyłącznie do gry"),56,170,1.02f,Paper);
        Label(TEXT("P      POCZTÓWKA ZE ŚWINOUJŚCIA"),56,214,1.35f,Mint);
        Label(TEXT("H      POWRÓT DO ŚWINOUJŚCIA    /    23:00"),56,248,1.29f,Mint);
        Label(TEXT("A      Kampania   •   10 scenariuszy"),56,282,1.23f,Paper);
        Label(FString::Printf(TEXT("Tab    Profil %d / 3      L  Wczytaj      U  Kontynuuj autozapis"),PC->ProfileIndex),56,320,1.11f,Gold);
        Label(TEXT("Enter  Cumowanie    T  Pokaz    N  Wiatr w basenie"),56,360,1.14f,Paper);
        Label(PC->bRegionReady ? TEXT("1  Stawa Młyny    2  Port    3  Kanał    4  Tarcze") : TEXT("Brak danych akwenu w Content/Data"),56,399,1.10f,Paper);
        Label(TEXT("5  Plaża    6  Międzyzdroje    7  Zatoka Pomorska"),56,429,1.10f,Paper);
        Label(TEXT("F1–F5  Misje klasyczne     F6 / Shift+1–7  Piaskownica"),56,459,1.10f,Paper);
        Label(FString::Printf(TEXT("−/=  Pogoda %d B      [ ]  Cele %d      N  Wiatr %s"),PC->MenuWeather,PC->MenuTargets,
            PC->bWind ? TEXT("wł.") : TEXT("wył.")),56,491,1.10f,Paper);
        const TCHAR* Quality[]={TEXT("Niska"),TEXT("Średnia"),TEXT("Wysoka"),TEXT("Epicka")};
        Label(FString::Printf(TEXT("C  Sterowanie    F10  Gamepad    F8  Grafika %s"),PC->bAutoQuality?TEXT("Auto"):Quality[PC->QualityLevel]),56,531,1.12f,Paper);
        Label(TEXT("O  O grze      Esc  Wyjście      F9  Zapis podczas rejsu"),56,569,1.13f,Mint);
        Label(PC->SaveNotice,56,606,1.04f,Gold);
        Label(TEXT("OpenFreeMap © OpenMapTiles   •   © OpenStreetMap contributors   ODbL 1.0"),56,651,.92f,Paper);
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
        TEXT("SPACJA   Podaj obie cumy"),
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
    Label(TEXT("W/S  Obie maszyny     Q/Z  Lewa     E/C  Prawa     X  Stop     A/D  Ster     Spacja  Cumy"),36,646,1.15f,Paper);
    Label(TEXT("V  Widok     P  Pauza     R  Nowa próba     T  Pokaz     M  Menu"),36,675,1.08f,Gold);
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
        Say(TEXT("STEROWANIE     /     C  zamknij"),48,36,Gold,1.4f);
        const TCHAR* Left[]={
            TEXT("W / S        Obie maszyny o stopień"),TEXT("Q / Z        Lewa maszyna"),TEXT("E / C        Prawa maszyna"),
            TEXT("X            Stop maszyn"),TEXT("A / D, ← →   Ster"),TEXT("V            Widok rufa / sterówka"),
            TEXT("U / O / Y    Rozglądanie, na wprost"),TEXT("F            Lornetka"),TEXT("8            Kamera operatora trału"),
            TEXT("9            Czysty obraz"),TEXT("Tab / B      Mapa / radar"),TEXT("H            Tempo"),
            TEXT("K / I        UKF"),TEXT("N            Trał: wystaw / podnieś"),TEXT("G            Działko 2 × 23 mm"),
            TEXT("J / L        Obrót działka"),TEXT("Spacja / LPM Ogień"),TEXT("- / =        Pogoda słabiej / silniej"),
            TEXT(", / .        Kierunek wiatru"),TEXT("0            Pogoda losowa"),TEXT("P / R / M    Pauza / powtórz / menu")};
        const TCHAR* Right[]={
            TEXT("GAMEPAD"),TEXT("Lewa gałka ↔      Ster płynnie"),TEXT("Prawa gałka ↔     Rozglądanie, obrót działka"),
            TEXT("Krzyżak ↑ / ↓     Obie maszyny"),TEXT("  + LB / RB       Lewa / prawa maszyna"),TEXT("Krzyżak ← / →     Operator / widok"),
            TEXT("LT + krzyżak ← →  Pogoda"),TEXT("RT + krzyżak ← →  Wiatr"),TEXT("A                 Ogień / cumy"),
            TEXT("B                 Stop, w pauzie wznów"),TEXT("X                 Trał"),TEXT("Y                 Działko, w pauzie restart"),
            TEXT("L3 / R3           Lornetka / na wprost"),TEXT("View / Menu       Mapa / pauza")};
        for (int32 I=0;I<int32(UE_ARRAY_COUNT(Left));++I) Say(Left[I],52,84+28*I,Paper,1.02f);
        for (int32 I=0;I<int32(UE_ARRAY_COUNT(Right));++I) Say(Right[I],680,84+28*I,I ? Paper : Gold,1.02f);
        Say(TEXT("Pocztówka i nocny rejs"),680,458,Gold,1.1f);
        Say(TEXT("Ins  Pora roku    PgUp/Dn  Czas    End  Mgła"),680,490,Paper);
        Say(TEXT("J  Aparat     WASD  Ruch     Q/E  Wysokość"),680,522,Paper);
        Say(TEXT("Strzałki  Obrót     −/=  Kąt     [ ]  Ekspozycja"),680,554,Paper);
        Say(TEXT("Enter  Zapis PNG     J  Wróć     L  VTS PL/EN"),680,586,Paper);
        Say(TEXT("F9  Zapisz rejs     7  Spacer po pokładzie"),680,618,Paper);
        return;
    }
    Say(TEXT("GAMEPAD     /     F10  zamknij"),48,36,Gold,1.4f);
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
