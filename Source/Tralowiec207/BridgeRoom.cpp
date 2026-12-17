#include "HarborGame.h"
#include "Components/StaticMeshComponent.h"

// Fictional next-generation bridge room, built from boxes attached to the vessel so it moves
// with the hull. Hull coordinates in metres: X forward, Y starboard (UE), Z up. Layout and
// equipment are an authored design (Docs/BRIDGE_DEVICES.md), not a real ship's plan.
namespace
{
const FColor Frame(41,46,51), Panel(31,33,38), Floor(61,64,66), Wall(102,107,115), Ceiling(158,161,163), Dark(8,10,13);
}

void AHarborController::BuildBridgeRoom()
{
    AActor* Ship=Vessel.Get();
    if (!Ship) return;
    auto B=[&](FVector At,FVector Size,FColor Tint){ UStaticMeshComponent* C=Block(At,Size,Tint,Ship); C->SetCastShadow(false); RoomParts.Add(C); return C; };
    B({6.2,0,4.0},{4.3,4.7,.06},Floor);
    B({6.2,0,6.62},{4.3,4.9,.08},Ceiling);
    B({4.05,0,5.3},{.08,4.9,2.6},Wall);
    for (int32 Side=-1;Side<=1;Side+=2)
    {
        B({6.2,2.42*Side,4.5},{4.3,.08,1.0},Wall);
        B({6.2,2.42*Side,6.45},{4.3,.08,.35},Frame);
        for (double X : {4.3,5.5,6.7,7.9}) B({X,2.42*Side,5.65},{.09,.1,1.3},Frame);
    }
    B({8.35,0,4.5},{.1,4.8,1.0},Wall);
    B({8.35,0,6.45},{.1,4.8,.35},Frame);
    for (double Y : {-1.85,-.95,0.,.95,1.85}) B({8.35,Y,5.65},{.08,.08,1.3},Frame);
    B({7.85,0,4.45},{.55,4.2,.9},Panel);
    B({7.55,0,4.95},{.55,4.2,.08},Frame);
    B({8.05,0,5.05},{.3,4.2,.3},Panel);
    for (double Y : {-1.5,-.5,.5,1.5}) B({7.98,Y,5.22},{.05,.92,.52},Dark);
    B({7.2,0,4.55},{.14,.14,1.0},Frame);
    Wheel=B({7.05,0,5.02},{.04,.42,.42},FColor(20,20,23));
    // Port lever on the starboard side of the wheel, as in the browser room (UE Y is starboard).
    LeverPort=B({7.42,.62,5.1},{.04,.04,.26},FColor(217,38,31));
    LeverStbd=B({7.42,.82,5.1},{.04,.04,.26},FColor(31,191,64));
    for (double Y : {1.4,.47,-.47}) Wipers.Add(B({8.28,Y,5.36},{.02,.02,.62},Dark));
    for (FVector Seat : {FVector(5.55,-1.25,4.45),FVector(6.25,.15,4.45)})
    {
        B(Seat,{.5,.5,.08},FColor(46,48,56));
        B(Seat+FVector(-.27,0,.3),{.08,.5,.62},FColor(46,48,56));
    }
}

void AHarborController::PresentBridgeRoom()
{
    const bool bShow=InBridge();
    for (UStaticMeshComponent* C : RoomParts) if (C) C->SetVisibility(bShow);
    if (!bShow) return;
    const Harbor::Bridge& B=BridgeState;
    // Levers pivot about their base: +-40 deg for full ahead / full astern.
    auto Lever=[](UStaticMeshComponent* C,double Value,double Y)
    {
        if (!C) return;
        const double A=Value*40.0;
        C->SetRelativeRotation(FRotator(-A,0,0));
        C->SetRelativeLocation(FVector(7.42-.12*FMath::Sin(A*Harbor::Rad),Y,4.98+.12*FMath::Cos(A*Harbor::Rad))*100);
    };
    Lever(LeverPort.Get(),B.leverPort,.62);
    Lever(LeverStbd.Get(),B.leverStbd,.82);
    if (Wheel) Wheel->SetRelativeRotation(FRotator(0,0,B.wheel));
    for (int32 I=0;I<Wipers.Num();++I)
        if (Wipers[I]) Wipers[I]->SetRelativeRotation(FRotator(0,0,B.wiperAngle-40.0));
}

void AHarborController::HandleBridgeKeys()
{
    auto Pressed=[this](const FKey& Key){ return WasInputKeyJustPressed(Key); };
    Harbor::Bridge& B=BridgeState;
    if (Pressed(EKeys::NumPadFive)) { if (B.autopilot==0) Harbor::setCourseTo(B,Sim.yaw); B.autopilot=B.autopilot>0 ? 0 : 1; }
    if (Pressed(EKeys::NumPadSeven)) Harbor::stepCourse(B,-1);
    if (Pressed(EKeys::NumPadNine)) Harbor::stepCourse(B,1);
    if (Pressed(EKeys::NumPadOne)) Harbor::stepCourse(B,-10);
    if (Pressed(EKeys::NumPadThree)) Harbor::stepCourse(B,10);
    if (Pressed(EKeys::L)) B.night=B.night>0 ? 0 : 1;
    if (Pressed(EKeys::J)) B.searchlight=B.searchlight>0 ? 0 : 1;
    if (Pressed(EKeys::Semicolon)) B.wipers=FMath::Fmod(B.wipers+1,3.0);
    if (Pressed(EKeys::Apostrophe)) B.navLights=FMath::Fmod(B.navLights+1,3.0);
    if (Pressed(EKeys::Backslash)) B.brightness=B.brightness>=1 ? .2 : FMath::Min(1.0,B.brightness+.2);
    if (Pressed(EKeys::Slash)) B.acknowledged=1;
    B.horn=IsInputKeyDown(EKeys::Tilde) ? 1 : 0;
    for (int32 I=0;I<Harbor::Devices;++I)
        if (IsInputKeyDown(EKeys::LeftControl) && Pressed(I==0 ? EKeys::F1 : I==1 ? EKeys::F2 : I==2 ? EKeys::F3 : I==3 ? EKeys::F4 : I==4 ? EKeys::F5 : EKeys::F6))
            Harbor::switchDevice(B,I,B.power[I]==0);
}
