#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// The crew at work: mooring parties on deck and on the quay, lookouts on the open bridge, the sweep
// team and the transfer of a casualty to a helicopter. Only a picture of what the simulation decides.
namespace
{
enum EJob { Stands, Walks_, Throws, Hauls, Kneels, Watches, Signals, Carries, Hangs, Catches, Jobs };
const TCHAR* JobMesh[Jobs]={TEXT("Stoi"),TEXT("Idzie"),TEXT("Rzut"),TEXT("Ciagnie"),TEXT("Kleka"),TEXT("Lornetka"),TEXT("Sygnal"),TEXT("Niesie"),TEXT("Lina"),TEXT("Lapie")};
constexpr int32 PerJob=9, RopeParts=150;
const FTransform Off(FQuat::Identity,FVector(0,0,-90000),FVector(.001));
// Height of the deck edge, from the outline in Tools/build_ship_hd.py.
double DeckAt(double X)
{
    const double P[][2]={{-19.2,1.5},{-18.2,1.79},{-13,1.81},{-7,1.86},{1,1.98},{7,2.22},{11,2.49},{13,2.65},{15,2.80},{17,2.94},{19.2,3.08}};
    for (int32 I=1;I<int32(UE_ARRAY_COUNT(P));++I)
        if (X<=P[I][0]) return FMath::Lerp(P[I-1][1],P[I][1],FMath::Clamp((X-P[I-1][0])/(P[I][0]-P[I-1][0]),0.,1.));
    return 3.08;
}
double Part(double T,double A,double B) { return FMath::Clamp((T-A)/(B-A),0.,1.); }
}

void AHarborController::BuildCrew()
{
    auto Group=[this](UStaticMesh* Mesh,UMaterialInterface* Look,int32 Count,int32 Data)
    {
        auto* G=NewObject<UInstancedStaticMeshComponent>(OceanActor.Get());
        G->SetupAttachment(OceanActor->GetRootComponent());
        G->SetMobility(EComponentMobility::Movable);
        G->SetStaticMesh(Mesh);
        G->SetMaterial(0,Look);
        G->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        G->SetAffectDistanceFieldLighting(false);
        G->SetNumCustomDataFloats(Data);
        G->RegisterComponent();
        TArray<FTransform> Start;
        Start.Init(Off,Count);
        G->AddInstances(Start,false);
        return G;
    };
    auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_People"));
    for (const TCHAR* Name : JobMesh)
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Baltic/City/SM_Zaloga_%s"),Name));
        if (!Mesh || !Skin) { CrewGroups.Reset(); return; }
        CrewGroups.Add(Group(Mesh,Skin,PerJob,2));
        CrewDress.Add(Mesh);
    }
    for (int32 J=0;J<Jobs;++J)
    {
        auto* Mesh=J==Hangs ? nullptr : LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Baltic/City/SM_ZalogaZima_%s"),JobMesh[J]));
        CrewDress.Add(Mesh ? Mesh : CrewDress[J].Get());
    }
    auto* Pipe=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Ropes=Group(Pipe,ShipCoat(TEXT("hawser")),RopeParts,0);
    Cords=Group(Pipe,ShipCoat(TEXT("white")),RopeParts,0);

    HeliRoot=NewObject<USceneComponent>(OceanActor.Get());
    HeliRoot->SetupAttachment(OceanActor->GetRootComponent());
    HeliRoot->SetMobility(EComponentMobility::Movable);
    HeliRoot->RegisterComponent();
    auto* City=CityMat ? static_cast<UMaterialInterface*>(CityMat.Get()) : LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_City"));
    const FVector Seat[]={FVector::ZeroVector,FVector(0,0,4.06),FVector(-9.5,.36,3.7),FVector::ZeroVector};
    const TCHAR* Names[]={TEXT("SM_Smiglowiec"),TEXT("SM_SmiglowiecWirnik"),TEXT("SM_SmiglowiecOgon"),TEXT("SM_Nosze")};
    for (int32 I=0;I<4;++I)
    {
        auto* C=NewObject<UStaticMeshComponent>(OceanActor.Get());
        C->SetupAttachment(I<3 ? HeliRoot.Get() : OceanActor->GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Baltic/City/%s"),Names[I])));
        C->SetMaterial(0,City);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetRelativeLocation(Seat[I]*100);
        C->SetVisibility(false);
        C->RegisterComponent();
        HeliParts.Add(C);
    }
}

void AHarborController::PresentCrew()
{
    if (CrewGroups.IsEmpty()) return;
    // Black jackets and woollen caps in winter and on any cold day.
    const bool bCold=Harbor::seasonOf(Sim)==3 || Harbor::airTemperature(Sim)<6;
    if (bCold!=bCrewCold)
    {
        bCrewCold=bCold;
        for (int32 J=0;J<Jobs;++J) CrewGroups[J]->SetStaticMesh(CrewDress[J+(bCold ? Jobs : 0)]);
    }
    const FTransform Hull=Vessel->GetActorTransform();
    const double Now=Sim.time;
    TArray<FTransform> Pose[Jobs];
    TArray<FVector2D> Data[Jobs];
    for (int32 J=0;J<Jobs;++J) { Pose[J].Init(Off,PerJob); Data[J].Init(FVector2D::ZeroVector,PerJob); }
    int32 Used[Jobs]={};
    // Pace 1 loops by itself, below zero it names the place in the cycle (M_People).
    auto Add=[&](EJob Job,const FTransform& At,double Pace,bool bShore)
    {
        if (Used[Job]>=PerJob) return;
        Data[Job][Used[Job]]=FVector2D(Pace,bShore ? 1 : 0);
        Pose[Job][Used[Job]++]=At;
    };
    auto Aboard=[&](EJob Job,double X,double Y,double Yaw,double Pace=1,double Z=-1)
    {
        Add(Job,FTransform(FRotator(0,Yaw,0),FVector(X,Y,Z<0 ? DeckAt(X)+.03 : Z)*100)*Hull,Pace,false);
    };
    TArray<FTransform> Line[2];
    // A hanging rope between two places, drawn up to a share of its length.
    auto Rope=[&](int32 Kind,const FVector& A,const FVector& B,double Sag,double Radius,double Share=1)
    {
        const int32 N=12;
        auto At=[&](double T) { return FMath::Lerp(A,B,T)-FVector(0,0,4*Sag*T*(1-T)); };
        for (int32 I=0;I<N && Line[Kind].Num()<RopeParts;++I)
        {
            const FVector P=At(Share*I/N), Q=At(Share*(I+1)/N);
            if ((Q-P).SizeSquared()<1e-6) continue;
            Line[Kind].Add(FTransform(FRotationMatrix::MakeFromZ(Q-P).ToQuat(),(P+Q)*50,FVector(2*Radius,2*Radius,(Q-P).Size()*1.04)));
        }
    };
    auto Deck=[&](double X,double Y,double Up) { return Hull.TransformPosition(FVector(X,Y,DeckAt(X)+Up)*100)*.01; };
    const double Scan=-1-FMath::Frac(GetWorld()->GetTimeSeconds()/11.), ScanB=-1-FMath::Frac(GetWorld()->GetTimeSeconds()/13.+.4);

    if (!InBridge() && !bMenu)
    {
        // Two lookouts behind the canvas of the open bridge.
        Aboard(Watches,4.02,-.15,0,Scan,6.30);
        if (Sim.sea<8) Aboard(Sim.voyage ? Watches : Stands,3.35,1.12,Sim.voyage ? 48 : 90,ScanB,6.30);
        if (Sim.sea<7) Aboard(Stands,6.95,2.5,90,1,4.28);       // officer on the starboard wing
    }
    if (!Sim.voyage)
    {
        const bool bDone=Sim.phase==Harbor::Berth, bBroken=Sim.phase==Harbor::Parted;
        const double T=bBroken ? -1 : bDone ? 99 : Sim.hauling>0 ? Sim.hauling : -1;
        constexpr double Quay=1.31;
        auto Ashore=[&](EJob Job,double X,double Y,double Yaw,double Pace=1) { Add(Job,FTransform(FRotator(0,Yaw,0),FVector(X,Y,Quay)*100),Pace,true); };
        // Four lines: head rope, stern rope and two springs. Ship end, bollard, start of the work.
        struct FLine { double X,Y,Shore,Late; };
        const FLine L[]={{14.0,2.35,15,0},{-14.4,2.95,-15,.35},{6.0,3.05,-4,1.4},{-2.2,3.15,4,1.7}};
        for (int32 I=0;I<4;++I)
        {
            const FLine& M=L[I];
            const double S=T<0 ? -1 : T-M.Late;
            const FVector Chock=Deck(M.X,M.Y,.36), Post(M.Shore,Harbor::PierY,1.80);
            const bool bEnd=I<2;
            const double Face=I%2 ? 8 : -8;
            // On deck: swing the line, throw, pay out, then take up the slack.
            const double Wind=-1-.5*Part(S,.15,.75);
            const EJob Job=S<0 ? (FMath::Abs(Sim.x)<14 && -Harbor::pointY(Sim,M.X,M.Y)<7 ? Throws : Stands) : S<1.4 ? Throws : bDone ? Stands : Hauls;
            Aboard(Job,M.X-.25,M.Y-.75,Job==Hauls ? 90+Face : 90,Job==Throws ? (S<0 ? -1 : Wind) : 1);
            if (bEnd) Aboard(S>1.4 && !bDone ? Hauls : Stands,M.X-1.5,M.Y-1.25,S>1.4 && !bDone ? 40 : 90);
            // On the quay: catch the line, pull the hawser over, drop its eye on the bollard.
            const double Stand=Harbor::PierY+1.5, Back=M.Shore+(M.Shore>0 ? -.4 : .4);
            if (S<.55) Ashore(S<0 ? Stands : Catches,Back,Stand,-90);
            else if (S<1.5) Ashore(Catches,Back,Stand,-90);
            else if (S<3.3) Ashore(Hauls,Back,Stand+.5*Part(S,1.5,3.3),-90);
            else if (S<4.9) Ashore(Kneels,M.Shore,Harbor::PierY+.95,-90);
            else Ashore(Stands,Back+.5,Stand+.7,-90);
            if (bEnd) Ashore(S>1.6 && S<3.5 ? Hauls : Stands,Back-.9,Stand+1.3,-90);
            if (S<0) continue;
            const FVector Hand=Deck(M.X-.1,M.Y-.4,1.75), Goal(Back,Stand-.4,Quay+1.2);
            if (S>.5 && S<3.5)
            {
                // The heaving line flies in an arc, then leads the hawser across.
                const double Fly=Part(S,.5,1.35);
                const FVector Tip=FMath::Lerp(Hand,Goal,Fly)+FVector(0,0,4*1.9*Fly*(1-Fly));
                if (Fly<1) { Rope(1,Hand,Tip,-.9*Fly*(1-.4*Fly),.011); Line[1].Add(FTransform(FQuat::Identity,Tip*100,FVector(.12,.12,.13))); }
                else Rope(1,FMath::Lerp(Chock,Goal,Part(S,1.6,3.4)),Goal,.25*(1-Part(S,1.6,3.4)),.011);
            }
            if (S>1.6)
            {
                const double Over=Part(S,1.6,3.4), On=Part(S,3.5,4.2);
                const FVector Eye=FMath::Lerp(FMath::Lerp(Chock,Goal,Over),Post,On);
                const double Tight=Part(S,4.4,7.5), Span=(Eye-Chock).Size();
                Rope(0,Chock,Eye,FMath::Lerp(.16*Span,.012*Span,Tight),.032);
                if (On>=1)
                    for (int32 K=0;K<8;++K)                 // the eye around the bollard
                    {
                        const double A=K*PI/4, B=(K+1)*PI/4;
                        const FVector P=Post+FVector(.36*FMath::Cos(A),.32*FMath::Sin(A),-.10), Q=Post+FVector(.36*FMath::Cos(B),.32*FMath::Sin(B),-.10);
                        if (Line[0].Num()<RopeParts) Line[0].Add(FTransform(FRotationMatrix::MakeFromZ(Q-P).ToQuat(),(P+Q)*50,FVector(.064,.064,(Q-P).Size()*1.1)));
                    }
            }
        }
        Ashore(T<0 ? Signals : Stands,.2,Harbor::PierY+3.2,-90);              // the berthing master shows the place
    }
    else if (!bMenu)
    {
        const bool bRescue=Sim.mission==8 && Campaign.stage>=2 && Campaign.stage<=5;
        const bool bSweep=Sim.gear!=Harbor::GearStowed && Sim.sea<8;
        if (bSweep)
        {
            const bool bMove=Sim.gear==Harbor::GearDeploying || Sim.gear==Harbor::GearRecovering;
            Aboard(bMove ? Hauls : Stands,-16.7,1.15,bMove ? 180 : 200);
            Aboard(bMove ? Hauls : Stands,-16.5,-.35,180);
            Aboard(bMove ? Kneels : Stands,-12.7,1.75,180);
            Aboard(bMove ? Signals : Watches,-15.3,2.35,180,bMove ? 1 : ScanB);
        }
        else if (!bRescue && Sim.sea<6 && Harbor::shelterAt(Sim.x,Sim.y)<.75)
        {
            // Mooring stations while the ship is in the river or between the breakwaters.
            Aboard(Stands,14.2,1.05,90); Aboard(Stands,14.0,-1.1,-90); Aboard(Stands,12.9,2.0,70);
            Aboard(Stands,-16.6,2.0,90); Aboard(Stands,-16.5,-.3,-90); Aboard(Stands,-14.9,2.3,110);
        }
        if (bRescue)
        {
            const double F=FMath::Clamp(Campaign.hoist/Harbor::HoistNeeded,0.,1.);
            const bool bUp=Campaign.stage==4 && F>.58, bGone=Campaign.stage==5;
            if (!bGone)
            {
                Aboard(bUp ? Signals : Kneels,-16.75,.75,0);
                Aboard(bUp ? Stands : Kneels,-14.35,.75,180);
            }
            else { Aboard(Stands,-16.75,.75,0); Aboard(Stands,-14.35,.75,180); }
            Aboard(Campaign.stage>=3 && !bGone ? Signals : Stands,-13.0,2.2,150);
            Aboard(Stands,-9.9,2.35,180);
        }
    }

    // The helicopter, its rescuer on the cable and the stretcher.
    const bool bFlying=Sim.voyage && Sim.mission==8 && Campaign.stage>=3 && Campaign.stage<=5 && !bMenu;
    for (int32 I=0;I<3;++I) HeliParts[I]->SetVisibility(bFlying);
    bool bLitter=Sim.voyage && Sim.mission==8 && Campaign.stage>=2 && Campaign.stage<=4 && !bMenu;
    FTransform Litter(FRotator::ZeroRotator,FVector(-15.55,.75,DeckAt(-15.55)+.12)*100);
    Litter=Litter*Hull;
    if (bFlying)
    {
        const double Dt=FMath::Clamp(GetWorld()->GetDeltaSeconds(),0.f,.1f);
        const FVector At(Campaign.heliX,Campaign.heliY,Campaign.heliZ);
        const double Pace=FVector::Dist2D(At,HeliAt)/FMath::Max(Dt,.001);
        if (FVector::Dist(At,HeliAt)>300) { HeliYaw=Campaign.heliYaw/Harbor::Rad; HeliTilt=0; }
        else if (Now>HeliTime) HeliTilt=FMath::FInterpTo(HeliTilt,FMath::Clamp(Pace/50,0.,1.)*(Campaign.stage==4 ? 2 : 9),Dt,1.2f);
        HeliAt=At; HeliTime=Now;
        // Over the deck it keeps the heading of the ship, with the hoist above the stretcher.
        const double Turn=Campaign.stage==4 ? Sim.yaw/Harbor::Rad : Campaign.heliYaw/Harbor::Rad;
        HeliYaw=FMath::FixedTurn(HeliYaw,Turn,45*Dt);
        const double Time=GetWorld()->GetTimeSeconds();
        const FRotator Lean(-HeliTilt+.5*FMath::Sin(Time*.7),HeliYaw,1.1*FMath::Sin(Time*.9));
        const FVector Shift=Campaign.stage==4 ? FRotator(0,HeliYaw,0).RotateVector(FVector(-2.45,-.65,0)) : FVector::ZeroVector;
        HeliRoot->SetWorldLocationAndRotation((At+Shift+FVector(0,0,.25*FMath::Sin(Time*.8)))*100,Lean);
        RotorTurn=FMath::Fmod(RotorTurn+1560*Dt,360.);
        HeliParts[1]->SetRelativeRotation(FRotator(0,RotorTurn,0));
        HeliParts[2]->SetRelativeRotation(FRotator(FMath::Fmod(RotorTurn*4.7,360.),0,0));
        if (Campaign.stage==4 && Campaign.hoist>0)
        {
            const double F=FMath::Clamp(Campaign.hoist/Harbor::HoistNeeded,0.,1.);
            const FVector Hook=HeliRoot->GetComponentTransform().TransformPosition(FVector(90,142,262))*.01;
            const FVector Low=Litter.GetLocation()*.01+FVector(0,0,.1);
            const double Down=F<.4 ? FMath::SmoothStep(.02,.4,F) : F<.58 ? 1 : 1-FMath::SmoothStep(.58,.99,F);
            const FVector End=FMath::Lerp(Hook-FVector(0,0,1.9),Low+FVector(0,0,.12),Down);
            const double Swing=.25*(1-Down)*FMath::Sin(Time*1.3);
            const FVector Load=End+FVector(Swing,.6*Swing,0);
            Add(Hangs,FTransform(FRotator(0,HeliYaw+90,0),(Load+FVector(0,0,-.1+(F>=.58 ? .15 : 0)))*100),1,true);
            Rope(1,Hook,Load+FVector(.2,0,1.62),0,.008);
            if (F>=.58)
            {
                Litter.SetLocation((Load+FVector(0,0,-.1))*100);
                for (double X : {-.95,.95}) Rope(1,Litter.TransformPosition(FVector(X*100,0,10))*.01,Load+FVector(.2,0,1.5),0,.008);
            }
        }
        // Downwash beats the sea into a ring of spray.
        if (Campaign.heliZ<45 && Dt>0)
        {
            WashDue+=Dt*70*(1-FMath::Clamp((Campaign.heliZ-16)/30,0.,1.));
            for (;WashDue>=1;WashDue-=1)
            {
                const double A=2*PI*FMath::FRand(), R=10+9*FMath::FRand();
                const FVector P(At.X+R*FMath::Cos(A),At.Y+R*FMath::Sin(A),0);
                if (FMath::Abs((P.X-Sim.x)*FMath::Sin(Sim.yaw)-(P.Y-Sim.y)*FMath::Cos(Sim.yaw))<4.4) continue;
                Puff(P+FVector(0,0,Harbor::waveAt(Sim,P.X,P.Y)+.3),FVector(FMath::Cos(A),FMath::Sin(A),.09)*(7+5*FMath::FRand()),1+.8*FMath::FRand(),1.1+.6*FMath::FRand(),.20);
            }
        }
    }
    else HeliAt=FVector(1e6,0,0);
    HeliParts[3]->SetVisibility(bLitter);
    if (bLitter) HeliParts[3]->SetWorldTransform(Litter);

    for (int32 J=0;J<Jobs;++J)
    {
        if (!Used[J] && !CrewShown[J]) continue;
        CrewShown[J]=Used[J]>0;
        CrewGroups[J]->SetVisibility(Used[J]>0);
        for (int32 I=0;I<PerJob;++I)
        {
            const float Two[2]={float(Data[J][I].X),float(Data[J][I].Y)};
            CrewGroups[J]->SetCustomData(I,MakeArrayView(Two,2),false);
        }
        CrewGroups[J]->BatchUpdateInstancesTransforms(0,Pose[J],true,true,false);
    }
    for (int32 K=0;K<2;++K)
    {
        auto* G=K ? Cords.Get() : Ropes.Get();
        G->SetVisibility(Line[K].Num()>0);
        if (Line[K].IsEmpty()) continue;
        while (Line[K].Num()<RopeParts) Line[K].Add(Off);
        Line[K].SetNum(RopeParts);
        G->BatchUpdateInstancesTransforms(0,Line[K],true,true,true);
    }
}
