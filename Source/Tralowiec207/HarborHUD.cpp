#include "HarborGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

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
        Panel(32,44,664,626);
        Label(TEXT("PROJEKT   207P     /     ORP GARDNO    631"),56,66,1.20f,Gold);
        Label(TEXT("Świna   /   207P"),55,101,2.4f,Paper);
        Label(TEXT("Cumowanie prawą burtą     •     Dwa żółte polery"),56,158,1.25f,Paper);
        Label(TEXT("ENTER    Rozpocznij manewr"),56,209,1.32f,Mint);
        Label(TEXT("T              Pokaz cumowania"),56,246,1.25f,Paper);
        Label(PC->bWind ? TEXT("N              Wiatr 4 m/s i prąd 0,065 m/s") : TEXT("N              Spokojny basen"),56,283,1.2f,Paper);
        Label(PC->bRegionReady ? TEXT("REJS     /     MIEJSCE STARTU") : TEXT("Brak danych akwenu w Content/Data"),56,341,1.35f,Gold);
        Label(TEXT("1   Stawa Młyny       2   Port       3   Kanał Piastowski"),56,386,1.25f,Paper);
        Label(TEXT("4   Tarcze 2 × 23 mm       5   Plaża w Świnoujściu"),56,423,1.25f,Mint);
        Label(TEXT("6   Międzyzdroje             7   Zatoka Pomorska"),56,460,1.25f,Paper);
        Label(TEXT("MISJE  0.3     /     ĆWICZENIA FIKCYJNE"),56,503,1.25f,Gold);
        Label(TEXT("F1 Wybrzeże   F2 Pogoda   F3 Trał   F4 Trał w sztormie   F5 Łączone"),56,538,1.12f,Paper);
        Label(FString::Printf(TEXT("F6 / Shift+1–7 Piaskownica    -/= Pogoda %d B    [ ] Cele %d"),PC->MenuWeather,PC->MenuTargets),56,569,1.12f,Mint);
        const TCHAR* Quality[]={TEXT("Niska"),TEXT("Średnia"),TEXT("Wysoka"),TEXT("Epicka")};
        Label(FString::Printf(TEXT("C Sterowanie    F10 Gamepad    F8 Grafika: %s"),Quality[FMath::Clamp(PC->QualityLevel,0,3)]),56,600,1.12f,Paper);
        Label(TEXT("OpenFreeMap © OpenMapTiles   •   © OpenStreetMap contributors   ODbL 1.0"),56,640,.94f,Paper);
        return;
    }
    if (S.voyage) { DrawVoyage(*PC); return; }
    if (PC->bClean) return;
    Panel(18,16,334,176);
    Label(PC->bDemo?TEXT("POKAZ    /    631"):TEXT("207P    /    631"),35,29,1.32f,Gold);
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
