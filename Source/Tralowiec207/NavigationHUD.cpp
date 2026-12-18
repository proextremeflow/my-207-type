#include "HarborGame.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FLinearColor Salt(.94f,.97f,.97f), SlateBlue(.54f,.69f,.75f), Brass(1,.59f,.16f), Ice(.39f,.86f,.91f);
const FLinearColor Navy(.0035f,.014f,.025f,.84f);
}

AHarborHUD::AHarborHUD()
{
    static ConstructorHelpers::FObjectFinder<UFont> Family(TEXT("/Engine/EngineFonts/Roboto"));
    Typeface=Family.Object;
}

void AHarborHUD::Caption(const FString& Value,float X,float Y,float Pixels,FLinearColor Color,bool Heavy)
{
    const float Scale=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const FVector2D At(FMath::RoundToFloat(.5f*Canvas->SizeX+(X-640)*Scale),
                       FMath::RoundToFloat(.5f*Canvas->SizeY+(Y-360)*Scale));
    FSlateFontInfo Font(Typeface.Get(),FMath::Max(6,FMath::RoundToInt(Pixels*Scale*.75f)),Heavy?TEXT("Bold"):TEXT("Regular"));
    FCanvasTextItem Run(At,FText::FromString(Value),Font,Color);
    Run.EnableShadow(FLinearColor(0,0,0,.62f),FVector2D(1,1));
    Canvas->DrawItem(Run);
}

void AHarborHUD::DrawNavigation(const AHarborController& PC)
{
    const Harbor::State& S=PC.Sim;
    const auto& Map=PC.Region;
    const float K=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float L=Canvas->SizeX*.5f-640*K,T=Canvas->SizeY*.5f-360*K;
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C)
    {
        DrawRect(C,L+X*K,T+Y*K,W*K,H*K);
    };
    auto Stroke=[&](double X,double Y,double X2,double Y2,FLinearColor C,float Width=1)
    {
        DrawLine(L+X*K,T+Y*K,L+X2*K,T+Y2*K,C,K*Width);
    };
    Box(30,26,310,64,Navy);
    Box(30,26,3,64,Brass);
    Caption(TEXT("KURS"),47,34,11,SlateBlue,true);
    Caption(TEXT("PRĘDKOŚĆ"),145,34,11,SlateBlue,true);
    Caption(TEXT("SONDA"),254,34,11,SlateBlue,true);
    Caption(FString::Printf(TEXT("%05.1f°"),Harbor::heading(S)),47,49,23,Salt,true);
    Caption(FString::Printf(TEXT("%.1f w."),Harbor::sog(S)/Harbor::Knot),145,49,23,Ice,true);
    Caption(FString::Printf(TEXT("%.1f m"),Harbor::echo(S,Map)),254,54,16,Salt,true);
    Box(983,26,267,64,Navy);
    Caption(FString::Printf(TEXT("%02d:%02d    /    ×%d      %d B    ·    %.0f m/s"),int(S.clock)/60,int(S.clock)%60,PC.TimeFactor,int(S.sea),Harbor::windSpeed(S)),999,35,16,Salt,true);
    Caption(FString::Printf(TEXT("Fala %.1f m     Widzialność %.1f km"),Harbor::waveHeight(S),Harbor::visibility(S)/1000.),999,61,13,SlateBlue);
    if (PC.CampaignId || S.coastalMode || S.mission || S.gear!=Harbor::GearStowed)
    {
        Box(30,99,455,39,Navy);
        FString Hint=PC.CampaignId || S.coastalMode ? PC.CampaignHint() :
            FString::Printf(TEXT("Ćwiczenie %d     •     Postęp %.0f %%     •     Trał %.0f %%"),S.mission,100*Harbor::missionProgress(S),100*S.gearOut);
        Caption(Hint,45,109,14,Brass,true);
    }
    if (PC.RadioUntil>S.time || S.coastalMode==2 || PC.WorldState.contacts>0)
    {
        Box(886,99,364,39,Navy);
        const TCHAR* Replies[]={TEXT("Port w zasięgu mapy gry"),TEXT("Odebrano meldunek pogodowy"),TEXT("Obsada na stanowiskach")};
        Caption(PC.WorldState.contacts>0 ? FString(TEXT("Kontakt z jednostką cywilną")) :
            S.coastalMode==2?PC.PortText():FString(Replies[PC.Radio]),901,109,13,Brass);
    }
    // North-up scope. Clip each coast segment against the range circle in screen space.
    constexpr double X=113,Y=569,R=76;
    for (int I=-75;I<=75;I+=2)
    {
        const float D=FMath::Sqrt(float(R*R-I*I));
        Box(X-D,Y+I,2*D,2.01f,Navy);
    }
    for (int I=0;I<72;++I)
    {
        const double A=I*Harbor::Pi/36,B=(I+1)*Harbor::Pi/36;
        const double U=FMath::Sin(A),V=-FMath::Cos(A);
        for (double Radius:{R*.5,R})
            Stroke(X+U*Radius,Y+V*Radius,X+FMath::Sin(B)*Radius,Y-FMath::Cos(B)*Radius,FLinearColor(.09f,.38f,.42f,.64f));
        if (I%3==0) Stroke(X+U*(R-4),Y+V*(R-4),X+U*R,Y+V*R,I%18?SlateBlue:Brass);
    }
    const double Range=PC.RadarRange;
    for (int J=Map.band(S.x-Range);J<=Map.band(S.x+Range);++J)
    for (int I=0;I<Map.count(J);++I)
    {
        const auto& Edge=Map.edge(J,I);
        if (J>Map.band(S.x-Range) && Map.band(FMath::Min(Edge.x,Edge.toX))!=J) continue;
        const FVector2D A=FVector2D(Edge.y-S.y,S.x-Edge.x)*(R/Range);
        const FVector2D D=FVector2D(Edge.toY-Edge.y,Edge.x-Edge.toX)*(R/Range);
        const double D2=D.SizeSquared();
        if (D2<1.e-7) continue;
        const double Mid=-(A|D)/D2;
        const double H=(R*R-(A+D*Mid).SizeSquared())/D2;
        if (H<0) continue;
        const double Lo=FMath::Max(0.,Mid-FMath::Sqrt(H)),Hi=FMath::Min(1.,Mid+FMath::Sqrt(H));
        if (Lo<Hi) Stroke(X+A.X+Lo*D.X,Y+A.Y+Lo*D.Y,X+A.X+Hi*D.X,Y+A.Y+Hi*D.Y,Ice,1.4f);
    }
    Stroke(X,Y,X+25*FMath::Sin(S.yaw),Y-25*FMath::Cos(S.yaw),Brass,2);
    Box(X-2,Y-2,4,4,Salt);
    Caption(TEXT("N"),108,500,11,Salt,true);
    Caption(FString::Printf(TEXT("%d m"),PC.RadarRange),93,621,11,Salt);
    Box(30,662,501,36,Navy);
    Caption(FString::Printf(TEXT("L  %+.0f %%     P  %+.0f %%      Ster  %+.0f°      Widok  %+.0f°     ×%d"),
        100*S.portCmd,100*S.stbdCmd,S.rudder/Harbor::Rad,PC.ViewTurn(),PC.Magnification),45,671,14,Salt,true);
    EngineBars(S,206,474);
    Box(734,662,516,36,Navy);
    Caption(TEXT("V  Widok     F12  Orbita     Tab  Mapa     F11  Przyrządy     9  Ukryj     M  Menu"),748,672,13,Salt);
}
