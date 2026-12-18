#include "HarborGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

// A single line under the live console displays: what the helmsman must see when the screens
// are out of view, the active alarm and the keys. The full pages are painted by BridgeScreens.cpp.
void AHarborHUD::DrawBridge(const AHarborController& PC)
{
    const Harbor::State& S=PC.Sim;
    const Harbor::Bridge& B=PC.BridgeState;
    const float K=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float L=(Canvas->SizeX-1280*K)*.5f, T=(Canvas->SizeY-720*K)*.5f;
    const bool bNight=B.night>0;
    const float Br=float(B.brightness);
    const FLinearColor Bg=bNight ? FLinearColor(.02f,0,0,.78f) : FLinearColor(.01f,.03f,.045f,.78f);
    const FLinearColor Fg=(bNight ? FLinearColor(1,.42f,.29f) : FLinearColor(.85f,.95f,.96f))*Br;
    const FLinearColor Dim=Fg*.6f;
    const FLinearColor Warn(1,.3f,.25f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C){ DrawRect(C,L+K*X,T+K*Y,K*W,K*H); };
    auto Item=[&](const TCHAR* Name,const FString& Value,float X,FLinearColor C)
    {
        Caption(Name,X,671,9.5f,Dim);
        Caption(Value,X,683,14.5f,C,true);
    };
    const bool bGyro=Harbor::deviceOn(B,1), bGnss=Harbor::deviceOn(B,0);
    Box(30,665,1220,39,Bg);
    Item(TEXT("KURS"),bGyro ? FString::Printf(TEXT("%05.1f°"),Harbor::headingDeg(S.yaw)) : FString(TEXT("---")),44,Fg);
    Item(B.autopilot>0 ? TEXT("AUTOPILOT") : TEXT("ZADANY"),FString::Printf(TEXT("%03.0f°"),Harbor::headingDeg(B.setCourse)),124,Fg);
    Item(TEXT("SOG"),bGnss ? FString::Printf(TEXT("%.1f w"),Harbor::sog(S)*1.94384) : FString(TEXT("---")),204,Fg);
    Item(TEXT("STER"),FString::Printf(TEXT("%+.0f°"),Harbor::rudderDeg(S)),274,Fg);
    Item(TEXT("SONDA"),FString::Printf(TEXT("%.1f m"),B.depth),334,B.depth<5 ? Warn : Fg);
    Item(TEXT("MASZYNY L / P"),FString::Printf(TEXT("%+.0f / %+.0f %%"),100*S.port,100*S.stbd),414,Fg);
    struct FAlarm { double Bit; const TCHAR* Name; };
    const FAlarm Alarms[]={{Harbor::AlarmFuel,TEXT("NISKI POZIOM PALIWA")},{Harbor::AlarmHeat,TEXT("TEMPERATURA MASZYNY")},{Harbor::AlarmShallow,TEXT("MAŁA GŁĘBOKOŚĆ")},
        {Harbor::AlarmGnss,TEXT("BRAK POZYCJI GNSS")},{Harbor::AlarmHeel,TEXT("DUŻY PRZECHYŁ")},{Harbor::AlarmGear,TEXT("AWARIA TRAŁU")},{Harbor::AlarmPower,TEXT("URZĄDZENIE WYŁĄCZONE")}};
    int32 Count=0;
    const TCHAR* First=nullptr;
    for (const FAlarm& A : Alarms) if (Harbor::hasAlarm(B,A.Bit)) { if (!First) First=A.Name; ++Count; }
    Item(TEXT("ALARMY"),First ? (Count>1 ? FString::Printf(TEXT("%s  +%d"),First,Count-1) : FString(First)) : FString(TEXT("BRAK")),560,First ? (B.acknowledged>0 ? Dim : Warn) : Fg);
    Caption(TEXT("Num5 autopilot   ·   Num7/9 kurs   ·   L tryb nocny   ·   V widok"),880,684,11,Dim);
}
