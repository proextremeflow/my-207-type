#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"

// Looking around with the mouse, the way ship games do it: the mouse turns the view about the ship or
// the head on board, the wheel sets the distance or the binoculars, the middle button looks ahead again.
// Presentation only: nothing here reaches the simulation, the save or the replay.
void AHarborController::ResetLook()
{
    LookYaw=LookPitch=0;
    LookDegrees=0;
    LookPad=0.f;
}

double AHarborController::ViewTurn() const
{
    return FRotator::NormalizeAxis(LookDegrees+LookPad+LookYaw);
}

double AHarborController::MouseLook(float DeltaSeconds)
{
    const double Dt=FMath::Min(.1,double(DeltaSeconds));
    ChaseNow=FMath::FInterpTo(ChaseNow,ChaseZoom,Dt,7.);
    if (bMenu || bPausedSim || bPhoto || bChart || !Sim.voyage) return 0;
    if (WasInputKeyJustPressed(EKeys::MiddleMouseButton)) { ResetLook(); Magnification=1; }
    const int32 Notch=int32(WasInputKeyJustPressed(EKeys::MouseScrollUp))-int32(WasInputKeyJustPressed(EKeys::MouseScrollDown));
    const bool bChase=ViewIndex==1 && !bOperator && !bGunner && !bDeckWalk;
    if (Notch && bChase && Magnification==1) ChaseZoom=FMath::Clamp(ChaseZoom*(Notch>0 ? .87 : 1.15),.42,4.2);
    else if (Notch && !bGunner && !bDeckWalk) Magnification=Notch>0 ? FMath::Min(4,Magnification*2) : FMath::Max(1,Magnification/2);

    float DX=0,DY=0;
    GetInputMouseDelta(DX,DY);
    // The engine scales the mouse with its axis setting (0.07 per count): about 0.1 degree per count at 100 %.
    const double Rate=1.45*MouseRate*.01/Magnification;
    const double Turn=FMath::Clamp(DX*Rate,-60.,60.), Nod=FMath::Clamp(DY*Rate,-40.,40.)*(bMouseInvert ? -1 : 1);
    if (bGunner) return FMath::Clamp(Turn*.9,-1.,1.);
    if (bDeckWalk)
    {
        DeckYaw=FMath::Fmod(DeckYaw+Turn*Harbor::Rad+3*Harbor::Pi,2*Harbor::Pi)-Harbor::Pi;
        LookPitch=FMath::Clamp(LookPitch+Nod,-60.,55.);
        return 0;
    }
    if (bOrbit && (Turn!=0 || Nod!=0)) { LookYaw+=OrbitYaw; bOrbit=false; OrbitYaw=OrbitTarget=0; }
    LookYaw=FRotator::NormalizeAxis(LookYaw+Turn);
    LookPitch=FMath::Clamp(LookPitch+Nod,bChase ? -70. : -50.,bChase ? 28. : 45.);
    return 0;
}

// The chase camera: a point on a sphere about the ship. Without any mouse movement it is the view of the earlier versions.
void AHarborController::ChaseView(const FVector& Origin,double Yaw,double Tilt,double Bank)
{
    const double Az=Yaw+OrbitYaw;
    const double Side=FMath::Abs(FMath::Sin((OrbitYaw+LookYaw)*Harbor::Rad));
    const double Back=57.+6.*Side, High=13.-5.*Side, Aim=3.5;
    const double Base=FMath::Atan2(High-Aim,Back)/Harbor::Rad, Reach=FMath::Sqrt(Back*Back+(High-Aim)*(High-Aim))*ChaseNow;
    const double Rise=FMath::Clamp(Base-LookPitch,2.5,78.);
    const double Flat=Reach*FMath::Cos(Rise*Harbor::Rad);
    FVector At=Origin+FVector(0,0,Aim+Reach*FMath::Sin(Rise*Harbor::Rad)+.38*Sim.heave)+
        FRotator(0,Az,0).RotateVector(FVector(-Flat,(-5.1+5.*Side)*FMath::Min(1.,ChaseNow),0));
    // Above land the camera passes over the trees and the roofs, above the sea it stays out of the waves.
    const bool bLand=bRegionReady && !Harbor::wet(Region,At.X,At.Y);
    const bool bMole=At.X>-1020 && At.X<260 && At.Y>-210 && At.Y<340;
    ChaseLift=FMath::FInterpTo(ChaseLift,bLand && !bMole ? FMath::Max(0.,19.-At.Z) : 0.,FMath::Min(.1,GetWorld()->GetDeltaSeconds()),2.2);
    At.Z=FMath::Max(At.Z+ChaseLift,2.2+Harbor::waveAt(Sim,At.X,At.Y)+.6);
    const double Extra=FMath::Max(0.,LookPitch-(Base-2.5));          // the camera is down at the water, the rest lifts the eyes
    const double Dip=(-9.4+5.9*Side)-(Rise-Base)+Extra-ChaseLift*.5;
    Camera207->SetActorLocationAndRotation(At*100,FRotator(FMath::Clamp(Dip/(Magnification>1 ? 1.4 : 1.)+Tilt*.48,-86.,40.),Az,Bank*.46));
    Camera207->GetCameraComponent()->SetFieldOfView(float(2.*FMath::Atan(.49/Magnification)/Harbor::Rad));
}

// The main menu shows the harbour entrance: the ship beside Stawa Młyny on a summer evening, with the traffic running.
void AHarborController::MenuScene()
{
    Sim=Harbor::State{};
    if (!bRegionReady) return;
    Harbor::embark(Sim,1);
    Sim.u=0;
    Sim.day=196;
    Harbor::setClock(Sim,1155);
    Sim.sea=Sim.seaGoal=2;
    WorldState=Harbor::World{};
    Harbor::initWorld(WorldState,Sim);
    BridgeState=Harbor::Bridge{};
    Harbor::initBridge(BridgeState,Sim);
    bWakeReset=true;
    BeachUpdate=-1;
    ViewIndex=1;
    Carry=0;
    bGunner=bOperator=bChart=bDeckWalk=false;
    ResetLook();
}

void AHarborController::MenuView()
{
    const double T=GetWorld()->GetTimeSeconds();
    const FVector Ship(Sim.x,Sim.y,0);
    const FVector Eye=Ship+FRotator(0,205,0).RotateVector(FVector(-64,1.6*FMath::Sin(T*.05),0))+FVector(0,0,6.4+.4*FMath::Cos(T*.067));
    Camera207->SetActorLocationAndRotation(Eye*100,FRotator(1.6,199.+.7*FMath::Sin(T*.04),0));
    Camera207->GetCameraComponent()->SetFieldOfView(56.f);
}
