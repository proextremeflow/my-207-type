#include "HarborGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void AHarborHUD::DrawVoyage(const AHarborController& PC)
{
    if (PC.InBridge() && !PC.bClean) DrawBridge(PC);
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
    // Rain streaks are part of the scene, so they stay in the clean view.
    const int32 Rain=FMath::RoundToInt(180*Harbor::rainOf(S)*(PC.QualityLevel+1)/3.f);
    if ((!PC.bChart || PC.bPhoto) && Rain>0)
    {
        const double Slant=FMath::Clamp(FMath::Sin(S.windFrom-S.yaw)*.6,-.6,.6);
        for (int32 I=0;I<Rain;++I)
        {
            const double X=FMath::Fmod(I*97.31+S.time*41*(1+I%3),1360.0)-40;
            const bool bSnow=Harbor::snowing(S);
            const double Y=FMath::Fmod(I*53.7+S.time*(bSnow?25+8*(I%5):620+97*(I%5)),760.0)-20;
            if (bSnow) { Box(X,Y,2,2,Snow); continue; }
            Line(X,Y,X+Slant*18,Y+18,FLinearColor(.79f,.87f,.9f,.33f),1);
        }
    }
    if (Harbor::seasonOf(S)==2 && (!PC.bChart || PC.bPhoto) &&
        S.x<-510 && S.x>-2500 && S.y<0 && S.y>-3200)
    {
        for (int32 I=0;I<5*(PC.QualityLevel+1);++I)
        {
            const double X=FMath::Fmod(I*167.1+S.time*(42.+3.*S.sea),1310.)-15.;
            const double Y=FMath::Fmod(I*75.2+S.time*(29.+I%4),748.)-14.;
            Line(X,Y,X+6.*FMath::Sin(3.*S.time+I),Y+3.,FLinearColor(.8f,.34f,.08f,.75f),2.f);
        }
    }
    if (PC.bPhoto) return;
    if (PC.bClean)
    {
        Say(TEXT("© OpenStreetMap contributors  •  ODbL 1.0"),1010,700,Snow,.8f);
        return;
    }
    const bool bBridge=PC.ViewIndex==2 && !PC.bGunner && !PC.bOperator && !PC.bDeckWalk;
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
        // The roll offsets the line of fire. The cross shows where a shot goes now (49 deg view).
        const float CX=float(640+640*FMath::Tan(Harbor::gunSway(S))/FMath::Tan(24.5*Harbor::Rad));
        for (int D : {-1,1})
        {
            Line(CX+D*8,360,CX+D*46,360,Gold,2);
            Line(CX,360+D*8,CX,360+D*33,Gold,2);
        }
        Box(CX-1,359,3,3,Gold);
        Box(485,406,310,45);
        if (S.targets)
            Say(FString::Printf(TEXT("2 × 23 mm   %+.1f°    cele %d / %d"),S.aim/Harbor::Rad,Harbor::clearedCount(S),S.targets),506,416,Gold,1.3f);
        else
            Say(FString::Printf(TEXT("2 × 23 mm   %+.1f°    %d / 3"),S.aim/Harbor::Rad,Harbor::hitCount(S)),506,416,Gold,1.3f);
        if (S.lastHit && S.time-S.shotTime<.55) Say(S.lastHit==2 ? TEXT("CEL ZALICZONY") : TEXT("TRAFIENIE"),560,299,Gold,1.35f);
    }
    // Weather, mission and fictional sweep status.
    const TCHAR* Gear[]={TEXT("Na pokładzie"),TEXT("Wystawianie"),TEXT("Wystawiony"),TEXT("Podnoszenie"),TEXT("AWARIA")};
    const TCHAR* Missions[]={TEXT("Rejs swobodny"),TEXT("Wybrzeże"),TEXT("Pogarszająca się pogoda"),TEXT("Trałowanie, spokojnie"),
                             TEXT("Trałowanie, sztorm"),TEXT("Ćwiczenie łączone"),TEXT("Piaskownica"),TEXT("Rozmieszczanie"),TEXT("MAYDAY"),TEXT("Zasłona dymna")};
    Box(12,108,560,S.mission ? 116+26 : 64+26);
    Say(FString::Printf(TEXT("POGODA  %.1f B  •  wiatr %.0f m/s z %03.0f°  •  fala %.1f m  •  widzialność %.1f km%s"),
        S.sea,Harbor::windSpeed(S),FMath::Fmod(S.windFrom/Harbor::Rad+360.,360.),Harbor::waveHeight(S),Harbor::visibility(S)/1000.,
        S.randomWeather ? TEXT("  •  losowa") : TEXT("")),25,118,Snow,.98f);
    const TCHAR* Seasons[]={TEXT("Wiosna"),TEXT("Lato"),TEXT("Jesień"),TEXT("Zima")};
    Say(FString::Printf(TEXT("%s  %.0f°C  %02d:%02d%s  •  mgła %.0f %%  •  PgUp/PgDn  Home  End  Ins"),
        Seasons[Harbor::seasonOf(S)],Harbor::airTemperature(S),int32(S.clock)/60,int32(S.clock)%60,
        S.clockRun ? TEXT(" ▶") : TEXT(""),100*S.fog),25,S.mission ? 222 : 170,Snow,.9f);
    {
        const Harbor::World& W=PC.WorldState;
        bool bGive=false;
        for (int32 Ci=0;Ci<Harbor::MaxCivil;++Ci) bGive|=W.cgive[Ci]>0;
        if (bGive || W.contacts>0)
            Say(FString::Printf(TEXT("%s%s"),bGive ? TEXT("Jednostka cywilna ustępuje drogi") : TEXT(""),
                W.contacts>0 ? *FString::Printf(TEXT("   KONTAKT z jednostką cywilną: %.0f"),W.contacts) : TEXT("")),25,S.mission ? 244 : 192,Gold,.9f);
        if (PC.bDeckWalk) Say(TEXT("SPACER PO POKŁADZIE  •  W/S krok  •  A/D obrót  •  Y na wprost  •  7 koniec"),400,560,Snow,.95f);
    }
    if (S.coastalMode) Say(PC.CampaignHint(),25,144,Gold,1.05f);
    else Say(FString::Printf(TEXT("TRAŁ  %s%s"),Gear[FMath::Clamp(S.gear,0,4)],S.gear!=Harbor::GearStowed ?
        *FString::Printf(TEXT("  •  %.0f %%  •  napięcie %.0f %%  •  obciążenie %.0f %%"),100*S.gearOut,100*S.tension,100*S.strain) : TEXT("")),
        25,144,S.gear==Harbor::GearFault ? FLinearColor(1,.35f,.3f) : Green,.98f);
    if (S.mission)
    {
        FString Goal;
        if (S.mission==1 || S.mission==2)
            Goal=FString::Printf(TEXT("Punkt %d/%d  •  %.1f Mm"),S.step+1,Harbor::checkpointCount(S),Harbor::checkpointRange(S,FMath::Min(S.step,Harbor::checkpointCount(S)-1))/1852.);
        else if (S.mission==5 && S.step==0) Goal=TEXT("Rejon ćwiczeń na Zatoce Pomorskiej");
        else if (S.mission==5 && S.step==2) Goal=FString::Printf(TEXT("Podnieś trał i wróć do portu  •  %.1f Mm"),Harbor::checkpointRange(S,0)/1852.);
        else Goal=FString::Printf(TEXT("Cele: wykryte %d, zaliczone %d z %d"),Harbor::foundCount(S),Harbor::clearedCount(S),S.targets);
        if (PC.CampaignId && (S.mission>=7 || S.gearType>0 || PC.Campaign.zone || PC.Campaign.shoal)) Goal=PC.CampaignHint();
        Say(PC.CampaignId ? PC.CampaignName(PC.CampaignId) :
            FString::Printf(TEXT("%s  •  %.0f %%"),Missions[FMath::Clamp(S.mission,0,9)],100*Harbor::missionProgress(S)),25,170,Gold,1.05f);
        Say(Goal,25,196,Snow,.98f);
    }
    Box(12,12,322,90);
    Say(FString::Printf(TEXT("KURS   %05.1f°     %.2f w.     ×%d"),Harbor::heading(S),Harbor::sog(S)/Harbor::Knot,PC.TimeFactor),25,24,Green,1.3f);
    Say(TEXT("NG 207   /   MAPA GRY"),25,60,Snow);
    Box(957,12,311,90);
    const TCHAR* Stations[]={TEXT("PORT"),TEXT("POGODA"),TEXT("ZAŁOGA")};
    const TCHAR* Reply[]={TEXT("Przystań w zasięgu mapy gry."),S.wind ? TEXT("Wiatr boczny 4 m/s.") : TEXT("Spokojne warunki."),
                          TEXT("Obsada na stanowiskach.")};
    Say(FString::Printf(TEXT("UKF    %s    /    SIM"),S.coastalMode?TEXT("VTS"):Stations[PC.Radio]),972,24,Gold,1.2f);
    if (S.coastalMode && PC.RadioUntil<=S.time) Say(PC.PortText(),972,61,Snow,.89f);
    else Say(PC.RadioUntil>S.time ? Reply[PC.Radio] : TEXT("K   Kanał      I   Wywołanie"),972,61,Snow);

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
        if (S.coastalMode==2)
        {
            const int32 Gate=Harbor::homeGate(S);
            const double DX=(Harbor::HomeY[Gate]-EY)*Scale,DY=(NX-Harbor::HomeX[Gate])*Scale;
            if (FMath::Abs(DX)<W && FMath::Abs(DY)<H) Box(CX+DX-4,CY+DY-4,8,8,Green);
        }
        for (int I=0;!S.coastalMode && I<3;++I)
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
    if (bBridge && !PC.bChart)
    {
        // Separate shaft feedback and demand markers on the fictional NG console.
        for (int32 I=0;I<2;++I)
        {
            const float X=I==0 ? 920.f : 1130.f;
            const float Achieved=float(I==0 ? S.port : S.stbd);
            const float Demand=float(I==0 ? S.portCmd : S.stbdCmd);
            Say(I==0 ? TEXT("NG   /   LEWA") : TEXT("NG   /   PRAWA"),X-80,558,Green,.94f);
            Box(X-80,591,160,6,Grid);
            Box(X+80*FMath::Min(Achieved,0.f),591,80*FMath::Abs(Achieved),6,Achieved<0 ? Gold : Green);
            Line(X,587,X,601,Snow);
            Line(X+80*Demand,585,X+80*Demand,603,Gold,2);
        }
    }
    Say(TEXT("W/S  Obie     Q/Z  Lewa     E/C  Prawa     X  Stop     A/D  Ster     V  Widok     Tab  Mapa     B  Radar"),29,625,Snow);
    Say(S.coastalMode ? TEXT("J  Zdjęcie    F  Lornetka    Ins  Pora roku    H  Tempo    L  PL/EN    F9  Zapis    P  Pauza    M  Menu") :
        PC.bGunner ? TEXT("J/L  Obrót      Spacja / LPM  Strzał      G  Wyjdź      R  Powtórz      P  Pauza      M  Menu") :
        TEXT("G  Działko   N  Trał   8  Operator   -/=  Pogoda   H  Czas   K/I  UKF   U/O  Obrót   F  Zoom   9  Czysty"),29,664,Gold);
    if (PC.bPausedSim || S.phase>=Harbor::Berth)
    {
        Box(335,249,610,S.mission && !PC.bPausedSim ? 230 : 175);
        Say(PC.bPausedSim ? TEXT("Pauza") : S.phase==Harbor::Complete ? TEXT("Misja wykonana") : S.phase==Harbor::Timeout ? TEXT("Koniec próby") : S.phase==Harbor::Outside ? TEXT("Granica mapy") :
            TEXT("Kontakt z brzegiem"),365,275,Gold,2);
        if (PC.CampaignId && !PC.bPausedSim && S.phase==Harbor::Complete)
            Say(FString::Printf(TEXT("%s  •  %.0f pkt"),*PC.CampaignName(PC.CampaignId),PC.Campaign.score),365,325,Green,1.1f);
        else if (S.mission && !PC.bPausedSim)
        {
            Say(FString::Printf(TEXT("Czas %.0f s  •  droga %.1f Mm  •  postęp %.0f %%"),S.time,S.dist/1852.,100*Harbor::missionProgress(S)),365,322,Snow,1.05f);
            Say(FString::Printf(TEXT("Cele %d / %d  •  strzały %d  •  awarie trału %d  •  max pogoda %.1f B"),
                Harbor::clearedCount(S),S.targets,S.trainingShots,S.faults,S.maxSea),365,348,Snow,1.05f);
        }
        Say(PC.bPausedSim ? TEXT("P   Wznów       R   Powtórz       M   Menu") :
            TEXT("R   Powtórz       M   Wybierz inny start"),365,S.mission && !PC.bPausedSim ? 430 : 366,Snow,1.25f);
    }
}
