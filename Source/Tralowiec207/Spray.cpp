#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// Water thrown into the air: the bow falling into a wave, waves hitting the breakwaters and spindrift
// torn off the crests in a gale. Only a picture, the simulation knows nothing about it.
namespace
{
constexpr int32 MaxPuffs=660;
const FTransform Gone(FQuat::Identity,FVector(0,0,-90000),FVector(.001));
double Any(double A,double B) { return A+(B-A)*FMath::FRand(); }
}

void AHarborController::BuildSpray()
{
    SprayMat=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_Spray")),this);
    SprayCards=NewObject<UInstancedStaticMeshComponent>(OceanActor.Get());
    SprayCards->SetupAttachment(OceanActor->GetRootComponent());
    SprayCards->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
    SprayCards->SetMaterial(0,SprayMat);
    SprayCards->SetNumCustomDataFloats(2);
    SprayCards->SetCastShadow(false);
    SprayCards->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SprayCards->SetTranslucentSortPriority(2);
    SprayCards->RegisterComponent();
    TArray<FTransform> Start;
    Start.Init(Gone,MaxPuffs);
    SprayCards->AddInstances(Start,false);
    // Places on the breakwaters that the open sea can reach, every few metres.
    for (const Harbor::Shore& E : Region.edges)
    {
        const double L=FMath::Sqrt(FMath::Square(E.toX-E.x)+FMath::Square(E.toY-E.y));
        for (double D=2;D<L;D+=5)
        {
            const FVector2D At(E.x+(E.toX-E.x)*D/L,E.y+(E.toY-E.y)*D/L);
            if (At.X<-1000 || At.Y<-580 || At.Y>1340 || Harbor::shelterAt(At.X,At.Y)<.4) continue;
            FVector2D Out(-(E.toY-E.y)/L,(E.toX-E.x)/L);
            if (Ashore(At.X+Out.X*2,At.Y+Out.Y*2)) Out*=-1;
            Walls.Add(FVector4(At.X,At.Y,Out.X,Out.Y));
        }
    }
    WallRest.Init(0,Walls.Num());
}

bool AHarborController::Ashore(double X,double Y) const
{
    bool bLand=false;
    for (int32 K=0;K<Region.count(Region.band(X));++K)
    {
        const Harbor::Shore& E=Region.edge(Region.band(X),K);
        if ((E.x>X)!=(E.toX>X) && E.y+(X-E.x)*(E.toY-E.y)/(E.toX-E.x)>Y) bLand=!bLand;
    }
    return bLand;
}

void AHarborController::Puff(FVector At,FVector V,double Size,double Life,double Alpha)
{
    const int32 Limit=FMath::Min(MaxPuffs,MaxPuffs*(1+QualityLevel)/3);
    if (Puffs.Num()<Limit) Puffs.Add({At,V,Size,Life,Alpha,0,Any(0,360)});
}

void AHarborController::PresentSpray(double Day)
{
    if (!SprayCards) return;
    const double Now=Sim.time, Step=Now-SprayTime;
    SprayTime=Now;
    if (Step<0 || Step>2 || !Sim.voyage) { Puffs.Reset(); BowSink=0; }
    const double Dt=FMath::Clamp(Step,0.,.1);
    const FVector Eye=Camera207->GetActorLocation()*.01, Look=Camera207->GetActorForwardVector();
    const double Blow=Harbor::windSpeed(Sim), From=Sim.windFrom+Harbor::Pi, Amp=.5*Harbor::openWave(Sim);
    const FVector Wind(Blow*FMath::Cos(From),Blow*FMath::Sin(From),0);
    if (Sim.voyage && Dt>0)
    {
        // The bow. Sheets of water leave both sides when it drops into a wave faster than it moves away.
        const FVector Ahead(FMath::Cos(Sim.yaw),FMath::Sin(Sim.yaw),0), Side(-Ahead.Y,Ahead.X,0);
        const double Keel=Sim.heave+17*FMath::Sin(Sim.pitch), Sea=Harbor::waveBody(Sim,17,0), Sink=Sea-Keel;
        const double Rate=FMath::Clamp((Sink-BowSink)/Dt,-9.,9.);
        BowSink=Sink;
        const double Head=FMath::Max(0.,Sim.u)*(1-.5*FMath::Max(0.,Ahead|Wind.GetSafeNormal()));
        const double Hit=Sink>-.1 ? FMath::Clamp((Rate+.16*Head*FMath::Min(1.,Amp)-.75)/2.6,0.,1.) : 0;
        const double Calm=.10*FMath::Clamp((Sim.u-4.5)/4.,0.,1.);
        BowDue+=Dt*(230*Hit+90*Calm);
        for (;BowDue>=1;BowDue-=1)
        {
            const double S=FMath::RandBool() ? 1 : -1, X=Any(11.5,18.2), Force=FMath::Max(Hit,Calm*2);
            const double Y=S*(.3+2.6*FMath::Pow(FMath::Max(0.,(18.4-X)/7.),.7));
            const FVector At(Harbor::pointX(Sim,X,Y),Harbor::pointY(Sim,X,Y),Harbor::waveBody(Sim,X,Y)+Any(0,.5));
            Puff(At,Ahead*Sim.u*Any(.55,.95)+Side*S*Any(1.2,2.2+4.2*Force)+FVector(0,0,Any(1.1,2+7.2*Force)),Any(.35,.6+.8*Force),Any(.7,1.1+1.1*Force),Any(.35,.55+.4*Force));
        }
        // Breakwaters. Their stone slope meets the water about three metres out. A crest that reaches
        // the stones goes up, then the wind carries it over the top.
        if (Amp>.5)
            for (int32 I=0;I<Walls.Num();++I)
            {
                const FVector4& W=Walls[I];
                if (WallRest[I]>Now || FVector2D::DistSquared(FVector2D(W.X,W.Y),FVector2D(Eye.X,Eye.Y))>FMath::Square(480.)) continue;
                const double Lee=Amp*Harbor::shelterAt(W.X,W.Y), Face=-(W.Z*Wind.X+W.W*Wind.Y)/FMath::Max(1.,Blow);
                if (Face<.05 || Harbor::waveAt(Sim,W.X+5*W.Z,W.Y+5*W.W)<.62*Lee) continue;
                const double Up=Lee*(1.1+4.4*FMath::Square(FMath::FRand()))*(.35+.75*Face);
                // One sea strikes some twenty metres of the wall at once, hardest in the middle.
                for (int32 N=FMath::Max(0,I-2);N<=FMath::Min(I+2,Walls.Num()-1);++N)
                {
                    const FVector4& B=Walls[N];
                    if (FVector2D::DistSquared(FVector2D(W.X,W.Y),FVector2D(B.X,B.Y))>FMath::Square(16.)) continue;
                    WallRest[N]=Now+Harbor::wavePeriod(Sim)*Any(.7,3.2);
                    const double High=Up*(1-.24*FMath::Abs(N-I));
                    if (High<.8) continue;
                    for (int32 K=0;K<5+int32(High*2);++K)
                        Puff(FVector(B.X+B.Z*Any(1.5,4.6)+Any(-2,2)*B.W,B.Y+B.W*Any(1.5,4.6)-Any(-2,2)*B.Z,Any(.5,1.6)),
                             FVector(B.Z*Any(-.8,1.6),B.W*Any(-.8,1.6),FMath::Sqrt(19.6*High)*Any(.4,1.08)),Any(.5,1.5)*(.7+.26*High),Any(1.2,1.8)+.2*High,Any(.5,.95));
                }
            }
        // Spindrift, from about 8 Beaufort.
        DriftDue+=Dt*110*FMath::SmoothStep(15.,27.,Blow);
        for (;DriftDue>=1;DriftDue-=1)
        {
            const double R=12+150*FMath::Square(FMath::FRand()), A=FMath::Atan2(Look.Y,Look.X)+Any(-1,1);
            const double X=Eye.X+R*FMath::Cos(A), Y=Eye.Y+R*FMath::Sin(A), Lee=Amp*Harbor::shelterAt(X,Y), Z=Harbor::waveAt(Sim,X,Y);
            if (Lee<.8 || Z<.6*Lee || Ashore(X,Y)) continue;
            Puff(FVector(X,Y,Z+.2),Wind*Any(.35,.6)+FVector(0,0,Any(.3,1.3)),Any(.6,1.5),Any(.9,1.8),Any(.14,.34));
        }
    }
    TArray<FTransform> Pose;
    Pose.Init(Gone,MaxPuffs);
    TArray<float> Data;
    Data.SetNumZeroed(2*MaxPuffs);
    for (int32 I=Puffs.Num()-1;I>=0;--I)
    {
        FSprayPuff& P=Puffs[I];
        P.Age+=Dt;
        if (P.Age>=P.Life || P.At.Z<-4) Puffs.RemoveAtSwap(I);
    }
    // Far puffs first, so the near ones cover them.
    Puffs.Sort([&](const FSprayPuff& A,const FSprayPuff& B) { return FVector::DistSquared(A.At,Eye)>FVector::DistSquared(B.At,Eye); });
    for (int32 I=0;I<Puffs.Num();++I)
    {
        FSprayPuff& P=Puffs[I];
        const double T=P.Age/P.Life;
        P.V+=(FVector(0,0,-9.81)+(Wind*.8-P.V)*(.35+1.1*T))*Dt;
        P.At+=P.V*Dt;
        const FVector Face=(Eye-P.At).GetSafeNormal();
        // The card follows the throw: a streak while it is fast, a cloud when it hangs.
        const FVector Along=(P.V-Face*(P.V|Face));
        const double Pull=FMath::Clamp(Along.Size()*.10,0.,1.3), Grow=P.Size*(.55+2.3*FMath::Sqrt(T));
        const FQuat Turn=FRotationMatrix::MakeFromZX(Face,Along.Size()>.3 ? Along : FVector::CrossProduct(Face,FVector::UpVector)).ToQuat();
        Pose[I]=FTransform(Turn,P.At*100,FVector(Grow*(1+Pull),Grow,1));
        Data[2*I]=float(P.Alpha*FMath::SmoothStep(0.,.08,T)*FMath::Pow(1-T,1.25));
        Data[2*I+1]=float(P.Seed);
    }
    const bool bAny=Puffs.Num()>0;
    SprayCards->SetVisibility(bAny);
    if (!bAny) return;
    for (int32 I=0;I<MaxPuffs;++I) SprayCards->SetCustomData(I,MakeArrayView(&Data[2*I],2),false);
    SprayCards->BatchUpdateInstancesTransforms(0,Pose,true,true,true);
    SprayMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.80f,.86f,.89f)*float(.035+.72*Day));
}
