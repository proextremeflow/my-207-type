#include "HarborGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void AHarborHUD::DrawVoyage(const AHarborController& PC)
{
    const Harbor::State& S=PC.Sim;
    const auto& Map=PC.Region;
    const float K=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float L=(Canvas->SizeX-1280*K)*.5f, T=(Canvas->SizeY-720*K)*.5f;
    const FLinearColor Ink(.006f,.023f,.033f,.94f), Sea(.014f,.085f,.11f,.99f), Snow(.92f,.97f,1);
    const FLinearColor Green(.29f,.95f,.71f), Gold(1,.62f,.14f), Grid(.09f,.28f,.28f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C=FLinearColor(.006f,.023f,.033f,.94f))
    {
        DrawRect(C,L+K*X,T+K*Y,K*W,K*H);
    };
    auto Line=[&](double X,double Y,double A,double B,FLinearColor C,float Width=1)
    {
        DrawLine(L+K*X,T+K*Y,L+K*A,T+K*B,C,K*Width);
    };
    auto Say=[&](const FString& Str,float X,float Y,FLinearColor Color,float Size=1.1f)
    {
        DrawText(Str,Color,L+K*X,T+K*Y,GEngine->GetMediumFont(),Size*K,false);
    };
    const bool bBridge=PC.ViewIndex==2 && !PC.bGunner;
    if (bBridge && !PC.bChart)
    {
        for (float X : {0.f,330.f,950.f,1280.f})
        {
            Line(X,0,640.f+(X-640)*1.13f,552,Ink,22);
            Line(X+8,0,648.f+(X-640)*1.13f,552,Grid,3);
        }
        Box(0,0,1280,56);
        Box(0,535,1280,185);
        Line(0,536,1280,536,Grid,4);
        for (int I=-5;I<=5;++I)
        {
            const float X=640+49*I;
            Say(FString::FromInt((FMath::RoundToInt(Harbor::heading(S))+I*5+360)%360),
                X-13,14,I==0 ? Gold : Snow);
            Line(X,37,X,I==0 ? 53 : 46,I==0 ? Gold : Grid,2);
        }
    }
    else if (!PC.bChart && PC.bGunner)
    {
        for (int D : {-1,1})
        {
            Line(640+D*8,360,640+D*46,360,Gold,2);
            Line(640,360+D*8,640,360+D*33,Gold,2);
        }
        Box(639,359,3,3,Gold);
        Box(485,406,310,45);
        Say(FString::Printf(TEXT("2 × 23 mm   %+.1f°    %d / 3"),S.aim/Harbor::Rad,Harbor::hitCount(S)),506,416,Gold,1.3f);
        if (S.lastHit && S.time-S.shotTime<.55) Say(TEXT("TRAFIENIE"),586,299,Gold,1.35f);
    }
    Box(12,12,322,90);
    Say(FString::Printf(TEXT("KURS   %05.1f°     %.2f w.     ×%d"),Harbor::heading(S),Harbor::sog(S)/Harbor::Knot,PC.TimeFactor),25,24,Green,1.3f);
    Say(FString::Printf(TEXT("GPS   %.4f N    %.4f E"),53.93+S.x/111300.,14.28+S.y/65500.),25,60,Snow);
    Box(957,12,311,90);
    const TCHAR* Stations[]={TEXT("PORT"),TEXT("POGODA"),TEXT("ZAŁOGA")};
    const TCHAR* Reply[]={TEXT("Przystań w zasięgu mapy gry."),S.wind ? TEXT("Wiatr boczny 4 m/s.") : TEXT("Spokojne warunki."),
                          TEXT("Obsada na stanowiskach.")};
    Say(FString::Printf(TEXT("UKF    %s    /    SIM"),Stations[PC.Radio]),972,24,Gold,1.2f);
    Say(PC.RadioUntil>S.time ? Reply[PC.Radio] : TEXT("K   Kanał      I   Wywołanie"),972,61,Snow);

    // Overview and north-up radar share the collision outline. Clip lines in map units.
    if (PC.bChart) Box(298,12,684,520,Sea);
    const auto Plot=[&](double CX,double CY,double Scale,double NX,double EY,double W,double H,bool bOverview)
    {
        Box(CX-W,CY-H,2*W,2*H,bOverview ? Sea : Ink);
        for (int I=-3;I<=3;++I)
        {
            Line(CX-W,CY+I*H/4,CX+W,CY+I*H/4,Grid);
            Line(CX+I*W/4,CY-H,CX+I*W/4,CY+H,Grid);
        }
        auto Segment=[&](const Harbor::Shore& P,FLinearColor C,float Thickness)
        {
            const double X=(P.y-EY)*Scale, Y=(NX-P.x)*Scale;
            const double DX=(P.toY-P.y)*Scale, DY=(P.x-P.toX)*Scale;
            double A=0,B=1;
            auto Clip=[&](double Start,double Delta,double Bound)
            {
                if (FMath::Abs(Delta)<1.e-9) return FMath::Abs(Start)<=Bound;
                const double U=(-Bound-Start)/Delta, V=(Bound-Start)/Delta;
                A=FMath::Max(A,FMath::Min(U,V)); B=FMath::Min(B,FMath::Max(U,V));
                return A<=B;
            };
            if (Clip(X,DX,W) && Clip(Y,DY,H)) Line(CX+X+A*DX,CY+Y+A*DY,CX+X+B*DX,CY+Y+B*DY,C,Thickness);
        };
        if (bOverview)
        {
            for (const auto& Edge : Map.edges) Segment(Edge,Green,1.4f);
        }
        else
        {
            const int32 Lo=Map.band(NX-H/Scale), Hi=Map.band(NX+H/Scale);
            for (int32 J=Lo;J<=Hi;++J)
                for (int32 I=0;I<Map.count(J);++I)
                {
                    const auto& Edge=Map.edge(J,I);
                    if (J==Lo || Map.band(FMath::Min(Edge.x,Edge.toX))==J) Segment(Edge,Green,1.4f);
                }
        }
        for (const auto& Edge : Map.trail) Segment(Edge,Gold,1.4f);
        for (int I=0;I<3;++I)
        {
            const double X=(Harbor::markerY(I)-EY)*Scale,Y=(NX-Harbor::markerX(I))*Scale;
            if (Harbor::afloat(S,I) && FMath::Abs(X)<W && FMath::Abs(Y)<H) Box(CX+X-2,CY+Y-2,5,5,Gold);
        }
        const double X=CX+(S.y-EY)*Scale,Y=CY+(NX-S.x)*Scale;
        Line(X,Y,X+25*FMath::Sin(S.yaw),Y-25*FMath::Cos(S.yaw),Snow,2.4f);
        Box(X-3,Y-3,6,6,Snow);
    };
    Plot(130,405,108.0/PC.RadarRange,S.x,S.y,108,108,false);
    Say(FString::Printf(TEXT("N   •   RADAR   %d m"),PC.RadarRange),29,302,Green,1);
    if (PC.bChart)
    {
        Plot(527,251,.0125,3450,3300,152,224,true);
        Say(TEXT("Zatoka Pomorska"),432,147,Snow);
        Say(TEXT("Świnoujście"),699,270,Snow);
        Say(TEXT("Międzyzdroje"),699,237,Snow);
        Say(TEXT("Karsibór"),699,358,Snow);
        Say(TEXT("Zalew Szczeciński"),699,447,Snow);
        Say(TEXT("TAB   Mapa gry     /     N ↑"),700,56,Gold);
        Say(TEXT("OpenFreeMap © OpenMapTiles   •   Data from OpenStreetMap   •   ODbL 1.0"),315,482,Snow,.98f);
        Say(TEXT("© OpenStreetMap contributors     openstreetmap.org/copyright"),315,503,Snow,.95f);
    }
    if (!PC.bChart && !PC.bGunner)
    {
        Box(901,474,364,54);
        Say(FString::Printf(TEXT("Widok   %+.0f°     /     Lornetka ×%d"),double(PC.LookDegrees),PC.Magnification),918,486,Snow);
    }
    Box(12,546,1256,163);
    Say(FString::Printf(TEXT("LOG   %+.1f w.      SONDA SIM   %.1f m      OBRÓT   %+.2f°/s      STER   %+.1f°"),
            S.u/Harbor::Knot,Harbor::echo(S,Map),S.r/Harbor::Rad,S.rudder/Harbor::Rad),29,556,Green,1.23f);
    Say(FString::Printf(TEXT("LEWA   %+.0f %%    wał %+.0f %%       PRAWA   %+.0f %%    wał %+.0f %%"),
            100*S.portCmd,100*S.port,100*S.stbdCmd,100*S.stbd),29,588,Snow,1.17f);
    Say(TEXT("W/S  Obie     Q/Z  Lewa     E/C  Prawa     X  Stop     A/D  Ster     V  Widok     Tab  Mapa     B  Radar"),29,625,Snow);
    Say(PC.bGunner ? TEXT("J/L  Obrót      Spacja / LPM  Strzał      G  Wyjdź      R  Powtórz      P  Pauza      M  Menu") :
        TEXT("G  Działko    H  Czas    K/I  UKF    U/O  Obrót    F  Zoom    Y  Środek    P  Pauza    R  Powtórz    M  Menu"),29,664,Gold);
    if (PC.bPausedSim || S.phase>=Harbor::Berth)
    {
        Box(335,249,610,175);
        Say(PC.bPausedSim ? TEXT("Pauza") : S.phase==Harbor::Outside ? TEXT("Granica mapy") :
            TEXT("Kontakt z brzegiem"),365,275,Gold,2);
        Say(PC.bPausedSim ? TEXT("P   Wznów       R   Powtórz       M   Menu") :
            TEXT("R   Powtórz       M   Wybierz inny start"),365,366,Snow,1.25f);
    }
}
