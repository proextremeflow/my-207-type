#include "HarborGame.h"

// Keyboard controls of the fictional bridge. The room itself is SM_Bridge (Tools/build_ship_hd.py),
// presented by ShipModel.cpp, with live displays drawn in BridgeScreens.cpp.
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
