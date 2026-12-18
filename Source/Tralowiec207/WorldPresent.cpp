#include "HarborGame.h"

// Walk the main deck of the 207P model: the deckhouse and the sweep gear are passed on the side
// walkways and the deck narrows towards both ends. Local Y is starboard here.
void AHarborController::DeckStep(float DeltaSeconds)
{
    const double Dt=FMath::Min(.25,double(DeltaSeconds));
    const double Walk=int32(IsInputKeyDown(EKeys::W))-int32(IsInputKeyDown(EKeys::S));
    const double Turn=int32(IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::O))-int32(IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::U));
    DeckYaw=FMath::Fmod(DeckYaw+Turn*1.6*Dt+3*Harbor::Pi,2*Harbor::Pi)-Harbor::Pi;
    const double Step=Walk*1.4*Dt;
    struct Obstacle { double Aft,Fore,Port,Starboard; };
    static const Obstacle Solid[]={
        {-10.9,10.2,-2.75,2.75},   // sweep floats, cable reel and deckhouse
        {10.2,13.2,-1.35,1.35},    // gun
        {-12.5,-10.9,-2.1,2.1},    // auxiliary casing and drums
        {-14.7,-12.5,-1.45,1.45},  // sweep winch
        {-16.8,-15.7,.95,1.95},    // crane
        {-18.2,-17.3,-1.1,1.1}};   // roller frame
    const auto Clear=[](double X,double Y)
    {
        for (const Obstacle& O : Solid) if (X>O.Aft && X<O.Fore && Y>O.Port && Y<O.Starboard) return false;
        return true;
    };
    const double X=FMath::Clamp(DeckX+FMath::Cos(DeckYaw)*Step,-18.6,17.0);
    const double Fore=FMath::Max(0.,X-9), Aft=FMath::Max(0.,-13-X);
    const double Half=3.1-.1*Aft-.16*Fore-.009*Fore*Fore;
    const double Y=FMath::Clamp(DeckY+FMath::Sin(DeckYaw)*Step,-Half,Half);
    // Slide along an obstacle instead of stopping dead.
    if (Clear(X,Y)) { DeckX=X; DeckY=Y; }
    else if (const double Kept=FMath::Clamp(DeckY,-Half,Half); Clear(X,Kept)) { DeckX=X; DeckY=Kept; }
    else if (Clear(DeckX,Y)) DeckY=Y;
}
