#include "HarborGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

// Bridge instruments in Unreal: conning, gyrocompass and anemometer, radar, chart and alarms,
// drawn as a console strip at the bottom of the room view. Every number comes from Sim and
// BridgeState. In the browser the same screens are projected onto the 3D console.
void AHarborHUD::DrawBridge(const AHarborController& PC)
{
    const Harbor::State& S=PC.Sim;
    const Harbor::Bridge& B=PC.BridgeState;
    const float K=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float L=(Canvas->SizeX-1280*K)*.5f, T=(Canvas->SizeY-720*K)*.5f;
    const bool bNight=B.night>0;
    const float Br=float(B.brightness);
    const FLinearColor Bg=bNight ? FLinearColor(.02f,0,0,.92f) : FLinearColor(.01f,.05f,.07f,.92f);
    const FLinearColor Fg=(bNight ? FLinearColor(1,.42f,.29f) : FLinearColor(.85f,.95f,.96f))*Br;
    const FLinearColor Hi=(bNight ? FLinearColor(1,.69f,.54f) : FLinearColor(.46f,.94f,.82f))*Br;
    const FLinearColor Warn(1,.3f,.25f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C){ DrawRect(C,L+K*X,T+K*Y,K*W,K*H); };
    auto Say=[&](const FString& Str,float X,float Y,FLinearColor C,float Size=.95f){ DrawText(Str,C,L+K*X,T+K*Y,GEngine->GetMediumFont(),Size*K,false); };
    auto Line=[&](double X,double Y,double A,double Bb,FLinearColor C,float W=1){ DrawLine(L+K*X,T+K*Y,L+K*A,T+K*Bb,C,K*W); };
    auto Notch=[](double Cmd)
    {
        static const TCHAR* Names[]={TEXT("CAŁA WSTECZ"),TEXT("3/4 WSTECZ"),TEXT("PÓŁ WSTECZ"),TEXT("WOLNO WSTECZ"),TEXT("B. WOLNO WSTECZ"),TEXT("STOP"),
            TEXT("B. WOLNO NAPRZÓD"),TEXT("WOLNO NAPRZÓD"),TEXT("PÓŁ NAPRZÓD"),TEXT("3/4 NAPRZÓD"),TEXT("CAŁA NAPRZÓD")};
        return Names[FMath::Clamp(Harbor::notchOf(Cmd)+5,0,10)];
    };
    const float Y0=520;
    // Conning.
    Box(20,Y0,300,190,Bg);
    Say(TEXT("CONNING"),30,Y0+6,Fg*.7f,.8f);
    const bool bGyro=Harbor::deviceOn(B,1), bGnss=Harbor::deviceOn(B,0);
    Say(FString::Printf(TEXT("KURS %s   ZADANY %03.0f°%s"),bGyro ? *FString::Printf(TEXT("%05.1f°"),Harbor::headingDeg(S.yaw)) : TEXT("---"),
        Harbor::headingDeg(B.setCourse),B.autopilot>0 ? TEXT(" AP") : TEXT("")),30,Y0+26,Fg);
    Say(bGnss ? FString::Printf(TEXT("SOG %.1f w   COG %03.0f°"),Harbor::sog(S)*1.94384,Harbor::headingDeg(Harbor::cog(S))) : FString(TEXT("SOG/COG ---")),30,Y0+46,Fg);
    Say(FString::Printf(TEXT("STW %.1f w   ROT %.0f°/min"),S.u*1.94384,Harbor::rateOfTurn(S)),30,Y0+66,Fg);
    Say(FString::Printf(TEXT("STER %.1f°   GŁĘB. %.1f m"),Harbor::rudderDeg(S),B.depth),30,Y0+86,B.depth<5 ? Warn : Fg);
    Say(FString::Printf(TEXT("L %s  wał %.0f%%  %.0f°C"),Notch(S.portCmd),100*S.port,B.tempPort),30,Y0+106,Fg);
    Say(FString::Printf(TEXT("P %s  wał %.0f%%  %.0f°C"),Notch(S.stbdCmd),100*S.stbd,B.tempStbd),30,Y0+126,Fg);
    Say(FString::Printf(TEXT("PRZECHYŁ %.1f°  PRZEGŁ. %.1f°  PALIWO %.0f%%"),S.roll/Harbor::Rad,S.pitch/Harbor::Rad,100*B.fuel),30,Y0+146,FMath::Abs(S.roll)>15*Harbor::Rad ? Warn : Fg);
    Say(FString::Printf(TEXT("%02d:%02d   %s"),int32(S.clock)/60,int32(S.clock)%60,bNight ? TEXT("TRYB NOCNY") : TEXT("")),30,Y0+166,Fg*.8f);
    // Gyro and wind rose.
    Box(330,Y0,300,190,Bg);
    const double Cx=410, Cy=Y0+100, R=70;
    for (int32 D=0;D<360;D+=30)
    {
        const double A=(D*Harbor::Rad)-S.yaw-Harbor::Pi/2;
        Line(Cx+FMath::Cos(A)*R,Cy+FMath::Sin(A)*R,Cx+FMath::Cos(A)*(R-10),Cy+FMath::Sin(A)*(R-10),Fg,1);
    }
    Line(Cx,Cy,Cx,Cy-R,Hi,3);
    const double Sc=B.setCourse-S.yaw-Harbor::Pi/2;
    Box(Cx+FMath::Cos(Sc)*(R-4)-3,Cy+FMath::Sin(Sc)*(R-4)-3,6,6,Hi);
    const double Cw=560, Tw=Harbor::trueWindFrom(S), Aw=Harbor::apparentAngle(S)+S.yaw;
    Line(Cw,Cy,Cw+FMath::Cos(Tw-Harbor::Pi/2)*60,Cy+FMath::Sin(Tw-Harbor::Pi/2)*60,Fg,3);
    Line(Cw,Cy,Cw+FMath::Cos(Aw-Harbor::Pi/2)*48,Cy+FMath::Sin(Aw-Harbor::Pi/2)*48,Hi,2);
    Say(FString::Printf(TEXT("WIATR %03.0f° %.1f m/s · POZ. %.0f° %.1f m/s"),Harbor::headingDeg(Tw),Harbor::trueWindSpeed(S),Harbor::apparentAngle(S)/Harbor::Rad,Harbor::apparentSpeed(S)),340,Y0+172,Fg,.8f);
    // Radar: own ship, coast samples and civilian vessels, head-up, with a sweep.
    Box(640,Y0,300,190,Bg);
    if (Harbor::deviceOn(B,2))
    {
        const double Rx=790, Ry=Y0+95, Rr=85, Range=B.range, Kk=Rr/Range, Cc=FMath::Cos(S.yaw), Ss=FMath::Sin(S.yaw);
        for (int32 I=0;I<Harbor::MaxCivil;++I)
        {
            const double Dx=PC.WorldState.cx[I]-S.x, Dy=PC.WorldState.cy[I]-S.y;
            if (FMath::Abs(Dx)>Range || FMath::Abs(Dy)>Range) continue;
            const double F=Dx*Cc+Dy*Ss, Rt=-Dx*Ss+Dy*Cc;
            Box(Rx+Rt*Kk-2,Ry-F*Kk-2,4,4,Hi);
        }
        const double Sw=FMath::Fmod(S.time*2*Harbor::Pi/2.5,2*Harbor::Pi)-Harbor::Pi/2;
        Line(Rx,Ry,Rx+FMath::Cos(Sw)*Rr,Ry+FMath::Sin(Sw)*Rr,Hi,2);
        Line(Rx,Ry,Rx,Ry-Rr,Fg*.6f,1);
        Say(FString::Printf(TEXT("RADAR %.1f km"),Range/1000),650,Y0+6,Fg*.7f,.8f);
    }
    else Say(TEXT("RADAR WYŁĄCZONY"),700,Y0+90,Fg*.6f);
    // Chart and alarms.
    Box(950,Y0,310,190,Bg);
    Say(TEXT("MAPA · NIE DO NAWIGACJI"),960,Y0+6,Fg*.7f,.8f);
    Say(bGnss ? FString::Printf(TEXT("%.5f N  %.5f E"),Harbor::latitude(S),Harbor::longitude(S)) : FString(TEXT("BRAK POZYCJI GNSS")),960,Y0+26,bGnss ? Fg : Warn);
    struct FAlarm { double Bit; const TCHAR* Name; };
    const FAlarm Alarms[]={{Harbor::AlarmFuel,TEXT("NISKI POZIOM PALIWA")},{Harbor::AlarmHeat,TEXT("TEMPERATURA MASZYNY")},{Harbor::AlarmShallow,TEXT("MAŁA GŁĘBOKOŚĆ")},
        {Harbor::AlarmGnss,TEXT("BRAK POZYCJI GNSS")},{Harbor::AlarmHeel,TEXT("DUŻY PRZECHYŁ")},{Harbor::AlarmGear,TEXT("AWARIA TRAŁU")},{Harbor::AlarmPower,TEXT("URZĄDZENIE WYŁĄCZONE")}};
    float Ya=Y0+52;
    for (const FAlarm& A : Alarms)
        if (Harbor::hasAlarm(B,A.Bit)) { Say(FString::Printf(TEXT("▲ %s"),A.Name),960,Ya,B.acknowledged>0 ? Fg*.6f : Warn,.85f); Ya+=18; }
    if (Ya==Y0+52) Say(TEXT("BRAK ALARMÓW"),960,Ya,Hi,.85f);
    Say(TEXT("Num5 AP · Num7/9 kurs · L noc · ; wycieraczki · ' światła · ` syrena · Ctrl+F1–F6 zasilanie"),960,Y0+168,Fg*.6f,.65f);
}
