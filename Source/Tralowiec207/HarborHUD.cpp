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
    if (PC->bMenu)
    {
        Panel(32,44,664,526);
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
        Label(TEXT("OpenFreeMap © OpenMapTiles   •   © OpenStreetMap contributors   ODbL 1.0"),56,520,.94f,Paper);
        return;
    }
    if (S.voyage) { DrawVoyage(*PC); return; }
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
