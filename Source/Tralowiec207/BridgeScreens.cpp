#include "HarborGame.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"

// Live pages of the four bridge displays, drawn at 15 Hz into render targets that the console
// meshes show. From port to starboard: conning, radar, chart, machinery and alarms.
// Every number comes from Sim and BridgeState. The chart is a game map, not for navigation.
namespace
{
constexpr float PageW=1024,PageH=512;

struct FPage
{
    UCanvas* C=nullptr;
    UFont* Font=nullptr;
    void Box(float X,float Y,float W,float H,FLinearColor Tint) const
    {
        FCanvasTileItem Tile(FVector2D(X,Y),FVector2D(W,H),Tint);
        Tile.BlendMode=SE_BLEND_Opaque;
        C->DrawItem(Tile);
    }
    void Line(double X,double Y,double X2,double Y2,FLinearColor Tint,float Width=2) const
    {
        FCanvasLineItem Stroke(FVector2D(X,Y),FVector2D(X2,Y2));
        Stroke.SetColor(Tint);
        Stroke.LineThickness=Width;
        C->DrawItem(Stroke);
    }
    void Text(const FString& Value,float X,float Y,float Pixels,FLinearColor Tint,bool bBold=false,float Centre=0) const
    {
        FSlateFontInfo Info(Font,FMath::RoundToInt(Pixels*.75f),bBold?TEXT("Bold"):TEXT("Regular"));
        FCanvasTextItem Run(FVector2D(X,Y),FText::FromString(Value),Info,Tint);
        Run.BlendMode=SE_BLEND_Translucent;
        if (Centre>0) Run.bCentreX=true;
        C->DrawItem(Run);
    }
    void Ring(double X,double Y,double R,FLinearColor Tint,float Width=1.5f,int32 N=72) const
    {
        for (int32 I=0;I<N;++I)
        {
            const double A=2*Harbor::Pi*I/N,B=2*Harbor::Pi*(I+1)/N;
            Line(X+R*FMath::Sin(A),Y-R*FMath::Cos(A),X+R*FMath::Sin(B),Y-R*FMath::Cos(B),Tint,Width);
        }
    }
};
}

void AHarborController::PaintScreens()
{
    const Harbor::State& S=Sim;
    const Harbor::Bridge& B=BridgeState;
    if (!ScreenFont) ScreenFont=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto"));
    const bool bNight=B.night>0;
    const FLinearColor Back=bNight ? FLinearColor(.012f,.0015f,.001f) : FLinearColor(.004f,.014f,.021f);
    const FLinearColor Card=bNight ? FLinearColor(.035f,.004f,.003f) : FLinearColor(.010f,.034f,.047f);
    const FLinearColor Ink=bNight ? FLinearColor(.75f,.16f,.08f) : FLinearColor(.66f,.80f,.84f);
    const FLinearColor Dim=Ink*.42f;
    const FLinearColor Key=bNight ? FLinearColor(1,.30f,.14f) : FLinearColor(.13f,.78f,.62f);
    const FLinearColor Gold(1,.46f,.07f),Alarm(1,.07f,.04f);
    const bool bGnss=Harbor::deviceOn(B,0),bGyro=Harbor::deviceOn(B,1);
    const double Yaw=S.yaw,CosY=FMath::Cos(Yaw),SinY=FMath::Sin(Yaw);
    auto Header=[&](const FPage& P,const TCHAR* Title,const FString& Right)
    {
        P.Box(0,0,PageW,PageH,Back);
        P.Box(0,0,PageW,46,Card);
        P.Box(0,46,PageW,3,Key*.5f);
        P.Text(Title,22,9,25,Ink,true);
        P.Text(Right,700,11,22,Dim);
    };
    const FString Clock=FString::Printf(TEXT("%02d:%02d     HAURATRONS NG"),int32(S.clock)/60,int32(S.clock)%60);

    for (int32 Index=0;Index<ScreenPages.Num();++Index)
    {
        FPage P;
        P.Font=ScreenFont;
        FVector2D Size;
        FDrawToRenderTargetContext Context;
        UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this,ScreenPages[Index],P.C,Size,Context);
        if (P.C && Index==0)
        {
            Header(P,TEXT("CONNING"),Clock);
            // Compass rose, head-up.
            const double X=250,Y=292,R=172;
            P.Ring(X,Y,R,Dim,2);
            P.Ring(X,Y,R-30,Dim*.6f,1);
            for (int32 D=0;bGyro && D<360;D+=10)
            {
                const double A=D*Harbor::Rad-Yaw;
                const double In=D%30 ? R-12 : R-24;
                P.Line(X+R*FMath::Sin(A),Y-R*FMath::Cos(A),X+In*FMath::Sin(A),Y-In*FMath::Cos(A),D%30 ? Dim : Ink,D%30 ? 1.5f : 2.5f);
                if (D%30==0)
                {
                    const TCHAR* Names[]={TEXT("N"),TEXT("E"),TEXT("S"),TEXT("W")};
                    P.Text(D%90==0 ? FString(Names[D/90]) : FString::FromInt(D/10),X+(R-46)*FMath::Sin(A)-9,Y-(R-46)*FMath::Cos(A)-13,21,D%90==0 ? Key : Ink,D%90==0);
                }
            }
            const double Set=B.setCourse-Yaw;
            P.Line(X+(R+4)*FMath::Sin(Set),Y-(R+4)*FMath::Cos(Set),X+(R-30)*FMath::Sin(Set),Y-(R-30)*FMath::Cos(Set),Gold,6);
            P.Line(X,Y-R-12,X,Y-R+34,Key,5);
            P.Text(bGyro ? FString::Printf(TEXT("%05.1f°"),Harbor::headingDeg(Yaw)) : FString(TEXT("---")),X-70,Y-30,50,Ink,true);
            P.Text(B.autopilot>0 ? FString::Printf(TEXT("AUTO  %03.0f°"),Harbor::headingDeg(B.setCourse)) : FString(TEXT("STER RĘCZNY")),X-64,Y+32,21,B.autopilot>0 ? Key : Dim,true);
            auto Cell=[&](float CX,float CY,float W,const TCHAR* Name,const FString& Value,const TCHAR* Unit,bool bWarn=false)
            {
                P.Box(CX,CY,W-10,98,Card);
                P.Text(Name,CX+14,CY+8,19,Dim,true);
                P.Text(Value,CX+14,CY+32,46,bWarn ? Alarm : Ink,true);
                P.Text(Unit,CX+W-62,CY+57,20,Dim);
            };
            Cell(500,66,260,TEXT("SOG"),bGnss ? FString::Printf(TEXT("%.1f"),Harbor::sog(S)/Harbor::Knot) : FString(TEXT("--")),TEXT("w."));
            Cell(760,66,250,TEXT("LOG"),FString::Printf(TEXT("%.1f"),S.u/Harbor::Knot),TEXT("w."));
            Cell(500,172,260,TEXT("GŁĘBOKOŚĆ"),Harbor::deviceOn(B,5) ? FString::Printf(TEXT("%.1f"),B.depth) : FString(TEXT("--")),TEXT("m"),B.depth<5);
            Cell(760,172,250,TEXT("OBRÓT"),FString::Printf(TEXT("%+.0f"),Harbor::rateOfTurn(S)),TEXT("°/min"));
            // Rudder and heel scales.
            auto Scale=[&](float CY,const TCHAR* Name,double Value,double Limit,const FString& Read,bool bWarn)
            {
                P.Box(500,CY,500,84,Card);
                P.Text(Name,514,CY+8,19,Dim,true);
                P.Text(Read,900,CY+5,23,bWarn ? Alarm : Ink,true);
                for (int32 I=-4;I<=4;++I) P.Line(750+I*54,CY+44,750+I*54,CY+(I%2 ? 54 : 60),Dim,2);
                P.Box(534,CY+62,432,7,Dim*.5f);
                const float W=float(FMath::Clamp(Value/Limit,-1.,1.)*216);
                P.Box(FMath::Min(750.f,750+W),CY+60,FMath::Abs(W),11,Value<0 ? FLinearColor(.75f,.05f,.04f) : FLinearColor(.05f,.6f,.2f));
                P.Box(747+W,CY+50,6,28,Ink);
            };
            Scale(282,TEXT("STER"),S.rudder,35*Harbor::Rad,FString::Printf(TEXT("%+.1f°"),Harbor::rudderDeg(S)),false);
            Scale(374,TEXT("PRZECHYŁ"),S.roll,30*Harbor::Rad,FString::Printf(TEXT("%+.1f°"),S.roll/Harbor::Rad),FMath::Abs(S.roll)>15*Harbor::Rad);
            P.Text(FString::Printf(TEXT("WIATR  %03.0f°  %.0f m/s     POZORNY  %+.0f°  %.0f m/s"),Harbor::headingDeg(Harbor::trueWindFrom(S)),
                Harbor::trueWindSpeed(S),Harbor::apparentAngle(S)/Harbor::Rad,Harbor::apparentSpeed(S)),504,470,20,Harbor::deviceOn(B,4) ? Ink : Dim*.4f);
        }
        else if (P.C && Index==1)
        {
            const double Range=B.range;
            Header(P,TEXT("RADAR"),FString::Printf(TEXT("%.2f Mm     HEAD UP"),Range/1852));
            if (!Harbor::deviceOn(B,2)) P.Text(B.power[2]>0 ? TEXT("NAGRZEWANIE") : TEXT("WYŁĄCZONY"),420,250,32,Gold,true);
            else
            {
                const double X=330,Y=281,R=222,K=R/Range;
                const double Sweep=FMath::Fmod(S.time*2*Harbor::Pi/2.5,2*Harbor::Pi);
                // Afterglow: an echo is bright right after the beam passes and fades until the next pass.
                auto Glow=[&](double Side,double Fore)
                {
                    const double Age=FMath::Fmod(Sweep-FMath::Atan2(Side,Fore)+4*Harbor::Pi,2*Harbor::Pi)/(2*Harbor::Pi);
                    return float(.25+.75*FMath::Pow(1-Age,1.8));
                };
                for (int32 I=0;I<46;++I)
                {
                    const double A=Sweep-I*.011;
                    P.Line(X,Y,X+R*FMath::Sin(A),Y-R*FMath::Cos(A),Key*(.16f*(1-I/46.f)),3);
                }
                for (double F : {.25,.5,.75,1.}) P.Ring(X,Y,R*F,Dim*(F==1. ? 1.f : .45f),F==1. ? 2 : 1);
                for (int32 J=Region.band(S.x-Range);J<=Region.band(S.x+Range);++J)
                    for (int32 I=0;I<Region.count(J);++I)
                    {
                        const auto& E=Region.edge(J,I);
                        const double L=Harbor::norm2d(E.toX-E.x,E.toY-E.y);
                        const int32 N=FMath::Clamp(int32(L*K/3.5),1,60);
                        for (int32 Q=0;Q<N;++Q)
                        {
                            const double F=double(Q)/N,DX=E.x+(E.toX-E.x)*F-S.x,DY=E.y+(E.toY-E.y)*F-S.y;
                            if (DX*DX+DY*DY>Range*Range) continue;
                            const double Fore=DX*CosY+DY*SinY,Side=-DX*SinY+DY*CosY;
                            P.Box(X+Side*K-1.8,Y-Fore*K-1.8,4,4,FLinearColor(.95f,.62f,.06f)*Glow(Side,Fore));
                        }
                    }
                int32 Row=0;
                P.Box(600,66,402,430,Card);
                P.Text(TEXT("JEDNOSTKI"),618,76,20,Dim,true);
                const TCHAR* Names[]={TEXT("Prom morski"),TEXT("Bielik II"),TEXT("Jacht"),TEXT("Kuter"),TEXT("Wycieczkowy"),
                    TEXT("Jacht"),TEXT("Kontenerowiec"),TEXT("Masowiec"),TEXT("Bielik III"),TEXT("Pilotówka")};
                for (int32 I=0;I<Harbor::MaxCivil;++I)
                {
                    const double DX=WorldState.cx[I]-S.x,DY=WorldState.cy[I]-S.y,D=Harbor::norm2d(DX,DY);
                    if (D>Range) continue;
                    const double Fore=DX*CosY+DY*SinY,Side=-DX*SinY+DY*CosY;
                    const FLinearColor Tint=D<250 ? Alarm : Key;
                    P.Box(X+Side*K-5,Y-Fore*K-5,10,10,Tint*Glow(Side,Fore));
                    const double V=WorldState.cyaw[I]-Yaw,Len=14+WorldState.cu[I]*4;
                    P.Line(X+Side*K,Y-Fore*K,X+Side*K+Len*FMath::Sin(V),Y-Fore*K-Len*FMath::Cos(V),Tint,2);
                    P.Text(Names[I],618,112+Row*52,23,Ink,true);
                    P.Text(FString::Printf(TEXT("%.0f m    namiar %03.0f°    %.0f w."),D,Harbor::headingDeg(FMath::Atan2(DY,DX)),WorldState.cu[I]/Harbor::Knot),618,137+Row*52,19,D<250 ? Alarm : Dim);
                    ++Row;
                }
                if (!Row) P.Text(TEXT("Brak echa w zasięgu"),618,116,21,Dim);
                P.Line(X,Y,X,Y-R,Ink*.6f,1.5f);
            }
        }
        else if (P.C && Index==2)
        {
            Header(P,TEXT("MAPA GRY  ·  NIE DO NAWIGACJI"),Clock);
            const double K=.092,X=512,Y=290;        // pixels per metre, north up
            const FLinearColor Coast=bNight ? FLinearColor(.5f,.10f,.04f) : FLinearColor(.72f,.60f,.30f);
            for (int32 I=-7;I<=7;++I)
            {
                const double Off=FMath::Fmod(S.y,926.)*K,OffN=FMath::Fmod(S.x,926.)*K;
                P.Line(X+I*926*K-Off,50,X+I*926*K-Off,PageH,Dim*.22f,1);
                P.Line(0,Y+I*926*K+OffN,PageW,Y+I*926*K+OffN,Dim*.22f,1);
            }
            const double SpanN=245/K,SpanE=520/K;
            for (int32 J=Region.band(S.x-SpanN);J<=Region.band(S.x+SpanN);++J)
                for (int32 I=0;I<Region.count(J);++I)
                {
                    const auto& E=Region.edge(J,I);
                    if (FMath::Min(E.y,E.toY)>S.y+SpanE || FMath::Max(E.y,E.toY)<S.y-SpanE) continue;
                    const double Y1=Y-(E.x-S.x)*K,Y2=Y-(E.toX-S.x)*K;
                    if (FMath::Max(Y1,Y2)<50) continue;
                    P.Line(X+(E.y-S.y)*K,FMath::Max(50.,Y1),X+(E.toY-S.y)*K,FMath::Max(50.,Y2),Coast,2.5f);
                }
            for (const auto& E : Region.trail)
            {
                const double Y1=Y-(E.x-S.x)*K,Y2=Y-(E.toX-S.x)*K;
                if (FMath::Min(Y1,Y2)<50) continue;
                P.Line(X+(E.y-S.y)*K,Y1,X+(E.toY-S.y)*K,Y2,FLinearColor(.75f,.10f,.42f),2);
            }
            for (int32 I=0;I<Harbor::MaxCivil;++I)
            {
                const double PX=X+(WorldState.cy[I]-S.y)*K,PY=Y-(WorldState.cx[I]-S.x)*K;
                if (PY>56 && PY<PageH && PX>0 && PX<PageW) P.Box(PX-4,PY-4,8,8,Key);
            }
            const double SX=FMath::Sin(Yaw),SY=-FMath::Cos(Yaw);
            P.Ring(X,Y,13,Ink,2.5f,24);
            P.Line(X,Y,X+SX*(20+S.u*14),Y+SY*(20+S.u*14),Ink,3);
            P.Box(0,464,PageW,48,Card);
            P.Text(bGnss ? FString::Printf(TEXT("%.4f° N     %.4f° E     COG %03.0f°     SOG %.1f w."),Harbor::latitude(S),Harbor::longitude(S),
                Harbor::headingDeg(Harbor::cog(S)),Harbor::sog(S)/Harbor::Knot) : FString(TEXT("BRAK POZYCJI GNSS")),22,473,23,bGnss ? Ink : Alarm,true);
            P.Text(TEXT("© OpenStreetMap"),846,478,17,Dim);
        }
        else if (P.C)
        {
            Header(P,TEXT("SIŁOWNIA I ALARMY"),Clock);
            for (int32 I=0;I<2;++I)
            {
                const float X=24+I*245;
                const double Shaft=I ? S.stbd : S.port,Order=I ? S.stbdCmd : S.portCmd,Heat=I ? B.tempStbd : B.tempPort;
                P.Box(X,66,230,372,Card);
                P.Text(I ? TEXT("PRAWA") : TEXT("LEWA"),X+16,74,21,I ? FLinearColor(.06f,.7f,.25f) : FLinearColor(.9f,.09f,.06f),true);
                P.Text(FString::Printf(TEXT("%+.0f %%"),100*Shaft),X+16,100,44,Ink,true);
                P.Box(X+24,164,44,250,Dim*.25f);
                const float H=float(FMath::Clamp(Shaft,-1.,1.)*125);
                P.Box(X+24,289-FMath::Max(H,0.f),44,FMath::Abs(H),H<0 ? Gold : Key);
                P.Line(X+18,289,X+74,289,Ink,2);
                P.Box(X+16,286-float(Order)*125,60,6,Gold);
                P.Text(TEXT("TEMP."),X+98,170,18,Dim,true);
                P.Text(FString::Printf(TEXT("%.0f °C"),Heat),X+98,192,31,Heat>95 ? Alarm : Ink,true);
                P.Text(TEXT("OBROTY"),X+98,248,18,Dim,true);
                P.Text(FString::Printf(TEXT("%.0f"),FMath::Abs(Shaft)*520),X+98,270,31,Ink,true);
                P.Text(TEXT("NASTAWA"),X+98,326,18,Dim,true);
                P.Text(FString::Printf(TEXT("%+.0f %%"),100*Order),X+98,348,31,Gold,true);
            }
            P.Text(TEXT("PALIWO"),24,456,20,Dim,true);
            P.Box(120,462,390,16,Dim*.3f);
            P.Box(120,462,390*float(B.fuel),16,B.fuel<.15 ? Alarm : Key);
            P.Text(FString::Printf(TEXT("%.0f %%"),100*B.fuel),430,482,20,Ink);
            P.Box(516,66,486,430,Card);
            struct FAlarm { double Bit; const TCHAR* Name; };
            const FAlarm List[]={{Harbor::AlarmFuel,TEXT("NISKI POZIOM PALIWA")},{Harbor::AlarmHeat,TEXT("TEMPERATURA MASZYNY")},{Harbor::AlarmShallow,TEXT("MAŁA GŁĘBOKOŚĆ")},
                {Harbor::AlarmGnss,TEXT("BRAK POZYCJI GNSS")},{Harbor::AlarmHeel,TEXT("DUŻY PRZECHYŁ")},{Harbor::AlarmGear,TEXT("AWARIA TRAŁU")},{Harbor::AlarmPower,TEXT("URZĄDZENIE WYŁĄCZONE")}};
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(List));++I)
            {
                const bool bOn=Harbor::hasAlarm(B,List[I].Bit);
                const bool bFlash=bOn && B.acknowledged<=0 && FMath::Fmod(S.time,1.)<.5;
                const float Y=80+I*45;
                P.Box(530,Y,458,39,bOn ? (bFlash ? Alarm : Alarm*.35f) : Back);
                P.Text(List[I].Name,548,Y+7,22,bOn ? FLinearColor(1,.9f,.85f) : Dim*.6f,bOn);
            }
            const TCHAR* Gear[]={TEXT("NA POKŁADZIE"),TEXT("WYSTAWIANIE"),TEXT("WYSTAWIONY"),TEXT("PODNOSZENIE"),TEXT("AWARIA")};
            P.Text(FString::Printf(TEXT("TRAŁ   %s"),Gear[FMath::Clamp(int32(S.gear),0,4)]),548,412,22,S.gear==Harbor::GearFault ? Alarm : Ink,true);
            P.Text(FString::Printf(TEXT("Wysunięcie %.0f %%     Napięcie %.0f %%"),100*S.gearOut,100*S.tension),548,444,20,Dim);
        }
        UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this,Context);
        ScreenPages[Index]->UpdateResourceImmediate(false);     // refreshes the mip chain seen from the helm
    }
}
