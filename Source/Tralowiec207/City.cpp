#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Świnoujście seen from the water: the town, the quays, the two city ferries with their cars and
// passengers, street traffic, walkers, the beach, lights. Places come from Content/Data/Swina.city
// (Tools/build_city.py), meshes from /Game/Baltic/City. Everything here is presentation: it reads the
// shared world and the clock, and never changes them.
namespace
{
constexpr double Street=1.55;                       // ground level of the town, metres
constexpr int32 DeckCars=24, DeckPeople=24, Sets=3; // one ferry: cars and walkers of three voyages
constexpr int32 CarsPerFerry=DeckCars*Sets, PeoplePerFerry=DeckPeople*Sets+10;
constexpr int32 MaxTraffic=64, MaxWalkers=190, MaxBathers=420, LampPool=12;

uint32 Mix(uint32 A) { A^=A>>16; A*=0x7feb352dU; A^=A>>15; A*=0x846ca68bU; return A^(A>>16); }
double Chance(uint32 A) { return double(Mix(A*2654435761U+11))/4294967296.; }

// Distance covered after T seconds on a way of Total metres: gather speed, cruise, brake.
double Travel(double Total,double T,double Speed,double Pull)
{
    if (T<=0 || Total<=0) return 0;
    const double Ramp=Speed*Speed/Pull;             // gathering speed and braking together
    const double V=Total<Ramp ? FMath::Sqrt(Total*Pull) : Speed;
    const double T1=V/Pull, Cruise=(Total-V*V/Pull)/V;
    if (T<T1) return .5*Pull*T*T;
    if (T<T1+Cruise) return .5*V*T1+V*(T-T1);
    const double Rest=2*T1+Cruise-T;
    return Rest<=0 ? Total : Total-.5*Pull*Rest*Rest;
}
const FTransform Away(FRotator::ZeroRotator,FVector(0,0,-90000),FVector(.001));
}

double FCityPath::Length() const { return S.IsEmpty() ? 0 : S.Last(); }
void FCityPath::Add(FVector2D At)
{
    S.Add(P.IsEmpty() ? 0 : S.Last()+FVector2D::Distance(P.Last(),At));
    P.Add(At);
}
// Before the first point and after the last one the line goes straight on.
FVector2D FCityPath::At(double D) const
{
    int32 I=1;
    while (I<P.Num()-1 && S[I]<D) ++I;
    const double L=FMath::Max(.01,S[I]-S[I-1]);
    return P[I-1]+(P[I]-P[I-1])*((D-S[I-1])/L);
}
FVector2D FCityPath::Way(double D) const { return (At(D+2.5)-At(D-2.5)).GetSafeNormal(); }

UInstancedStaticMeshComponent* AHarborController::CityGroup(const TCHAR* Name,int32 Reach,bool bShadow,bool bPeople)
{
    auto* Group=NewObject<UInstancedStaticMeshComponent>(Terrain.Get());
    Group->SetupAttachment(Terrain->GetRootComponent());
    Group->SetMobility(EComponentMobility::Movable);
    Group->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Baltic/City/%s"),Name)));
    Group->SetMaterial(0,bPeople ? PeopleMat.Get() : CityMat.Get());
    Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Group->SetCastShadow(bShadow);
    Group->SetAffectDistanceFieldLighting(false);
    if (bPeople)
    {
        Group->SetNumCustomDataFloats(1);
        Group->WorldPositionOffsetDisableDistance=22000;
    }
    Group->RegisterComponent();
    CityGroups.Add(Group);
    CityReach.Add(Reach);
    return Group;
}

UStaticMeshComponent* AHarborController::CityPart(const TCHAR* Name,FVector At,double Yaw)
{
    auto* Part=NewObject<UStaticMeshComponent>(Terrain.Get());
    Part->SetupAttachment(Terrain->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Baltic/City/%s"),Name)));
    Part->SetMaterial(0,CityMat);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetRelativeLocationAndRotation(At*100,FRotator(0,Yaw,0));
    Part->RegisterComponent();
    return Part;
}

bool AHarborController::InsideCity(double X,double Y) const
{
    return bCityReady && X>-3330 && X<260 && Y>-2950 && Y<1150;
}

bool AHarborController::LoadCity()
{
    auto* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_City"));
    auto* Walkers=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_People"));
    if (!Parent || !Walkers || !FFileHelper::LoadFileToStringArray(CityLines,*FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Data/Swina.city"))))
    {
        UE_LOG(LogTemp,Error,TEXT("Missing town: Content/Data/Swina.city or /Game/Baltic/M_City. See Docs/Swina.md"));
        return false;
    }
    CityMat=UMaterialInstanceDynamic::Create(Parent,this);
    PeopleMat=UMaterialInstanceDynamic::Create(Walkers,this);
    return CityLines.Num()>100;
}

void AHarborController::BuildCity()
{
    if (!bCityReady) return;
    TMap<FString,UInstancedStaticMeshComponent*> Groups;
    auto Put=[&](const FString& Name,int32 Reach,bool bShadow,FVector At,double Yaw,FVector Size=FVector(1))
    {
        auto*& Group=Groups.FindOrAdd(Name);
        if (!Group) Group=CityGroup(*Name,Reach,bShadow);
        Group->AddInstance(FTransform(FRotator(0,Yaw,0),At*100,Size),true);
    };
    FRandomStream Seeds(1907);
    for (const FString& Line : CityLines)
    {
        TArray<FString> W;
        if (Line.IsEmpty() || Line[0]=='#' || Line.ParseIntoArray(W,TEXT(" "))<4) continue;
        auto N=[&W](int32 I){ return W.IsValidIndex(I) ? FCString::Atod(*W[I]) : 0.; };
        const int32 Kind=FCString::Atoi(*W[1]);
        auto Trace=[&](int32 From)
        {
            FCityPath Path;
            for (int32 I=From;I+1<W.Num();I+=2) Path.Add({N(I),N(I+1)});
            return Path;
        };
        if (W[0]==TEXT("cell")) CityPart(*W[1],{N(2),N(3),0},0);
        else if (W[0]==TEXT("tree")) PlantTree(Kind,{N(2),N(3),N(4)},N(5),Seeds.FRandRange(0,360));
        else if (W[0]==TEXT("car")) Put(FString::Printf(TEXT("SM_Auto%d"),Kind),900,true,{N(2),N(3),N(4)},N(5));
        else if (W[0]==TEXT("rock")) Put(FString::Printf(TEXT("SM_Glaz%d"),Kind),1000,true,{N(2),N(3),N(4)},N(5),FVector(N(6)));
        else if (W[0]==TEXT("box")) Put(FString::Printf(TEXT("SM_Skrzynia%d"),Kind),2600,true,{N(2),N(3),N(4)},N(5));
        else if (W[0]==TEXT("crane")) Put(FString::Printf(TEXT("SM_Zuraw%d"),Kind),9000,true,{N(2),N(3),N(4)},N(5));
        else if (W[0]==TEXT("moor")) { Put(W[1],2600,true,{N(2),N(3),0},N(4)); }
        else if (W[0]==TEXT("lamp"))
        {
            Put(FString::Printf(TEXT("SM_Lampa%d"),Kind),Kind ? 4200 : 1600,Kind==1,{N(2),N(3),N(4)},N(5));
            CityLamps.Add(FVector4(N(2),N(3),N(4)+(Kind ? 20.6 : 5.5),Kind));
        }
        else if (W[0]==TEXT("beacon")) Sparks.Add({FVector(N(2),N(3),N(4)),Kind ? 1 : 0,3.,1.,.45*CitySparkSeed++});
        else if (W[0]==TEXT("walk")) Walks.Add(Trace(1));
        else if (W[0]==TEXT("drive")) Drives.Add(Trace(1));
        else if (W[0]==TEXT("slip")) Slips[(Kind==1 ? 0 : 2)+(FCString::Atoi(*W[2])&1)]=Trace(3);
    }
    CityLines.Empty();

    // Landmarks. The sails of Stawa Młyny stand still, as they do in the port.
    CityPart(TEXT("SM_Mlyny"),{-422,-170,1.74},35);
    CityPart(TEXT("SM_Smigi"),FVector(-422,-170,1.74)+FRotator(0,35,0).RotateVector(FVector(2.45,0,8.3)),35);
    CityPart(TEXT("SM_Latarnia"),{-1547,260,Street-.1},-100);
    // Lateral buoys of the approach, red to port of an incoming vessel.
    for (int32 I=0;I<4;++I)
        for (int32 Side=0;Side<2;++Side)
        {
            const double X=620+430*I, Mid=X<1400 ? -250-50*(X-390)/1010 : -300-300*(X-1400)/2600;
            BuoyAt.Add(FVector(X,Mid+(Side ? -118 : 118),Side));
            BuoyParts.Add(CityPart(Side ? TEXT("SM_Boja1") : TEXT("SM_Boja0"),{X,Mid,0},40*I));
            Sparks.Add({FVector(X,Mid+(Side ? -118 : 118),3.9),Side,Side ? 4. : 3.,.8,.7*I+.3*Side});
        }
    // Small lights that keep a least apparent size, so a lamp still reads as a lamp two miles away.
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const FColor Glow[]={FColor(255,38,20),FColor(40,255,110),FColor(255,236,200)};
    for (int32 I=0;I<3;++I)
    {
        auto* Group=NewObject<UInstancedStaticMeshComponent>(Terrain.Get());
        Group->SetupAttachment(Terrain->GetRootComponent());
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetStaticMesh(Ball);
        Group->SetMaterial(0,Paint(Glow[I],6));
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCastShadow(false);
        Group->SetAffectDistanceFieldLighting(false);
        Group->RegisterComponent();
        SparkGroups.Add(Group);
    }
    LanternGlow=Block({-1547,260,63.2},{1,1,1},FColor(255,214,140),Terrain.Get());
    LanternGlow->SetStaticMesh(Ball);
    LanternGlow->SetMaterial(0,Paint(FColor(255,214,140),6));
    LanternGlow->SetCastShadow(false);
    for (int32 I=0;I<LampPool;++I)
    {
        auto* Light=NewObject<UPointLightComponent>(Terrain.Get());
        Light->SetupAttachment(Terrain->GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->IntensityUnits=ELightUnits::Candelas;
        Light->SetLightColor(FColor(255,192,120));
        Light->SetIntensity(0);
        Light->RegisterComponent();
        LampLights.Add(Light);
    }

    // Movers. Every car and walker owns one instance for good, so it keeps its colour and its clothes.
    auto Fleet=[&](FCityFleet& F,const TCHAR* Mesh,const TArray<int32>& Kinds,int32 Count,int32 Reach,bool bPeople)
    {
        for (int32 K=0;K<6;++K) F.Groups.Add(CityGroup(*FString::Printf(TEXT("%s%d"),Mesh,K),Reach,true,bPeople));
        F.Poses.SetNum(6);
        F.Paces.SetNum(6);
        for (int32 I=0;I<Count;++I)
        {
            const int32 K=Kinds[Mix(I*7+3)%Kinds.Num()];
            F.Slots.Add(FIntPoint(K,F.Poses[K].Add(Away)));
            F.Paces[K].Add(-1);
        }
        for (int32 K=0;K<6;++K) if (F.Poses[K].Num()) F.Groups[K]->AddInstances(F.Poses[K],false,true);
    };
    Fleet(Cars,TEXT("SM_Auto"),{0,0,1,1,1,2,2,2,3,4,5},2*CarsPerFerry+MaxTraffic,1500,false);
    Fleet(People,TEXT("SM_Czlowiek"),{0,0,1,1,2,2,3,3,5},2*PeoplePerFerry+MaxWalkers,900,true);
    Fleet(Bathers,TEXT("SM_Czlowiek"),{4,4,4,1,3,5},MaxBathers,1300,true);
    for (const TCHAR* Name : {TEXT("SM_Parasol0"),TEXT("SM_Parasol1"),TEXT("SM_Parasol2"),TEXT("SM_Parasol3"),
                              TEXT("SM_Parawan0"),TEXT("SM_Parawan1"),TEXT("SM_Parawan2"),TEXT("SM_Parawan3"),TEXT("SM_Kosz")})
        BeachGroups.Add(CityGroup(Name,1500,true));
    // Where the beach meets the water, every 12 m.
    for (int32 I=0;I<95;++I)
    {
        double X=-900;
        while (X<-780 && !Harbor::wet(Region,X,-930-12.*I)) X+=2;
        BeachLine.Add(X);
    }

    const TCHAR* Vessels[]={TEXT("SM_Prom"),TEXT("SM_Bielik2"),TEXT("SM_Jacht"),TEXT("SM_Kuter"),TEXT("SM_Wycieczkowy"),
        TEXT("SM_Jacht"),TEXT("SM_Kontenerowiec"),TEXT("SM_Masowiec"),TEXT("SM_Bielik3"),TEXT("SM_Pilot")};
    static_assert(UE_ARRAY_COUNT(Vessels)==Harbor::MaxCivil);
    for (int32 K=0;K<Harbor::MaxCivil;++K)
    {
        CivilParts.Add(CityPart(Vessels[K],FVector::ZeroVector,0));
        auto* Light=NewObject<UPointLightComponent>(Terrain.Get());
        Light->SetupAttachment(Terrain->GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->RegisterComponent();
        Light->SetAttenuationRadius(Harbor::bigShip(K) ? 22000.f : 7000.f);
        Light->SetLightColor(FLinearColor(1.f,.95f,.85f));
        Light->SetIntensity(0.f);
        CivilLights.Add(Light);
    }
    for (int32 I=0;I<2;++I) Sails.Add(CityPart(TEXT("SM_Zagle"),FVector::ZeroVector,0));
    for (int32 I=0;I<4;++I) Ramps.Add(CityPart(TEXT("SM_BielikRampa"),FVector::ZeroVector,0));
    for (const TCHAR* Name : {TEXT("SM_MewaTulow"),TEXT("SM_MewaLewe"),TEXT("SM_MewaPrawe")})
    {
        auto* Group=CityGroup(Name,1400,false);
        TArray<FTransform> Hidden;
        Hidden.Init(Away,Harbor::MaxBirds);
        Group->AddInstances(Hidden,false,true);
        GullParts.Add(Group);
    }
    Swans=CityGroup(TEXT("SM_Labedz"),900,false);
    const FVector2D Pond[]={{-1795,-470},{-1801,-463},{-1806,-474},{-845,-735},{-838,-742},{-846,-751},{-2440,-1390},{-2446,-1383}};
    for (const FVector2D& P : Pond)
        if (Harbor::wet(Region,P.X,P.Y)) { SwanAt.Add(P); Swans->AddInstance(FTransform(P.IsZero() ? FVector::ZeroVector : FVector(P.X,P.Y,0)*100),true); }
    UE_LOG(LogTemp,Display,TEXT("CITY %d groups, %d walks, %d drives, %d lamps, %d trees groups"),CityGroups.Num(),Walks.Num(),Drives.Num(),CityLamps.Num(),TreeGroups.Num());
}

void FCityFleet::Put(int32 Slot,const FTransform& Pose,float Pace)
{
    const FIntPoint At=Slots[Slot];
    Poses[At.X][At.Y]=Pose;
    if (Paces[At.X][At.Y]!=Pace) { Paces[At.X][At.Y]=Pace; if (Pace>=0) Groups[At.X]->SetCustomDataValue(At.Y,0,Pace,false); }
}
void FCityFleet::Show()
{
    for (int32 K=0;K<Groups.Num();++K)
        if (Poses[K].Num()) Groups[K]->BatchUpdateInstancesTransforms(0,Poses[K],true,true,false);
}

// View distances follow the quality level. The far town never disappears, only its small things.
void AHarborController::CityQuality()
{
    if (CityLevel==QualityLevel) return;
    CityLevel=QualityLevel;
    const double K[]={.45,.75,1.,1.5};
    const double Scale=K[FMath::Clamp(QualityLevel,0,3)];
    for (int32 I=0;I<CityGroups.Num();++I)
    {
        const float End=float(CityReach[I]*100*Scale);
        CityGroups[I]->SetCullDistances(int32(End*.85f),int32(End));
        if (CityReach[I]<=1000) CityGroups[I]->SetCastShadow(QualityLevel>0 && CityReach[I]>900 ? true : QualityLevel>1);
    }
    for (auto& Group : TreeGroups) Group->SetCullDistances(int32(330000*Scale),int32(390000*Scale));
    PeopleCount=-1;
}

// One landing of a city ferry, as a timetable in seconds of the stop. Cars of the arriving voyage
// leave first, the queue on the quay drives on after them. D runs from the quay edge inland and is
// negative on board, so a car passes the ramp without any switch of coordinates.
void AHarborController::PresentFerry(int32 Which)
{
    const int32 K=Which ? 8 : 1;
    const Harbor::World& W=WorldState;
    const double Stop=Harbor::FerryDwell;
    double& Last=FerryWait[Which];
    if (W.cwait[K]>Last+50) ++FerryTrip[Which];
    Last=W.cwait[K];
    const bool bDock=W.cwait[K]>0;
    const double T=bDock ? Stop-W.cwait[K] : 0;
    const int32 Here=W.cdir[K]>0 ? 0 : 1;           // landing of departure: 0 Uznam, 1 Warszów
    const double Quay=Here==0 ? -1 : 1;             // end of the hull that lies at it
    const int32 Trip=FerryTrip[Which];
    FerryGone[Which]=bDock ? 0 : FerryGone[Which]+FMath::Clamp(Sim.time-CityTime,0.,5.);
    const FRotator Heading(0,W.cyaw[K]/Harbor::Rad,0);
    const FVector Hull(W.cx[K],W.cy[K],.12*FMath::Sin(Sim.time*.7+K));
    constexpr double Edge=26.2;                     // middle of the hull to the quay edge
    const bool bLate=Sim.clock<330 || Sim.clock>1320;
    const double Load=bLate ? .25 : .82;

    // Ramps: down while the traffic runs, up at sea. The free end always stays up.
    for (int32 End=0;End<2;++End)
    {
        const double Side=End ? 1 : -1;
        const double Low=bDock && Side==Quay ? FMath::SmoothStep(0.,6.,T)*(1-FMath::SmoothStep(91.,97.,T)) : 0.;
        UStaticMeshComponent* Ramp=Ramps[2*Which+End];
        Ramp->SetWorldLocationAndRotation((Hull+Heading.RotateVector(FVector(Side*24.7,0,1.95)))*100,
            FRotator(FMath::Lerp(62.,-2.2,Low),Heading.Yaw+(Side<0 ? 180 : 0),0));
    }

    auto OnDeck=[&](double X,double Y,double Z,double Yaw)
    {
        return FTransform(FRotator(0,Heading.Yaw+Yaw,0),(Hull+Heading.RotateVector(FVector(X,Y,Z)))*100);
    };
    // Beyond the ramp a car follows the road, before it the axis of the hull. The two blend on the ramp.
    auto Ashore=[&](int32 Landing,double D,double Side,bool bInland)
    {
        const FCityPath& Path=Slips[2*Which+Landing];
        const FVector2D Way=D<3 ? (Path.P[1]-Path.P[0]).GetSafeNormal() : Path.Way(D), At=Path.At(D);
        const double Z=D<-6.5 ? 1.95 : FMath::Lerp(1.95,Street+.17,FMath::Clamp((D+6.5)/6.5,0.,1.));
        FVector Spot(At.X-Way.Y*Side,At.Y+Way.X*Side,Z);
        double Yaw=FMath::Atan2(Way.Y,Way.X)/Harbor::Rad;
        if (bDock && Landing==Here && D<4)
        {
            const double Road=FMath::SmoothStep(-6.5,4.,D), Out=Heading.Yaw+(Quay<0 ? 180 : 0);
            const FVector Deck=Hull+Heading.RotateVector(FVector(Quay*(D+Edge),Quay*Side,0));
            Spot=FMath::Lerp(FVector(Deck.X,Deck.Y,Z),Spot,Road);
            Yaw=Out+Road*FRotator::NormalizeAxis(Yaw-Out);
        }
        return FTransform(FRotator(0,Yaw+(bInland ? 0 : 180),0),Spot*100);
    };
    const double Lane[]={-3.9,-1.35,1.35,3.9};
    for (int32 Set=0;Set<Sets;++Set)
    {
        // Part of this set now: 0 on board or boarding, 1 waiting at the other landing, 2 leaving or gathering here.
        const int32 Part=((Set-Trip)%Sets+Sets)%Sets;
        const int32 Voyage=Part==0 ? Trip : Part==1 ? Trip+1 : bDock ? Trip-1 : Trip+2;
        for (int32 J=0;J<DeckCars;++J)
        {
            const int32 Slot=Which*CarsPerFerry+Set*DeckCars+J, Row=J/4, L=J%4;
            FTransform Pose=Away;
            const bool bUsed=Chance(uint32(Voyage*977+Which*131+J*17+5))<Load && (QualityLevel>0 || J%2==0);
            const double X=-15.5+6.2*Row, Y=Lane[L];
            // Place in the queue for a departure from landing A: the far end of the deck fills first.
            auto Rank=[&](int32 A){ return (A==0 ? 5-Row : Row)*4+L; };
            auto QueueD=[&](int32 N){ return 15+7.*(N/2); };
            auto QueueSide=[&](int32 N){ return N%2 ? -4.5 : -1.7; };
            if (bUsed && Part==0)
            {
                const int32 N=Rank(Here);
                const double Begin=38+1.15*N;
                if (!bDock || T>=94) Pose=OnDeck(X,Y,1.95,Here==0 ? 0 : 180);
                else
                {
                    const double From=QueueD(N), To=Quay*X-Edge, D=From-Travel(From-To,T-Begin,6.5,1.4);
                    const double Mixed=FMath::SmoothStep(-5.,13.,D);
                    Pose=Ashore(Here,D,FMath::Lerp(Quay*Y,QueueSide(N),Mixed),false);
                }
            }
            else if (bUsed && Part==1) { const int32 N=Rank(1-Here); Pose=Ashore(1-Here,QueueD(N),QueueSide(N),false); }
            else if (bUsed && bDock)
            {
                // The voyage that has just arrived: it sailed from the other landing, so it faces this one.
                const int32 N=Rank(1-Here);
                const double From=Quay*X-Edge, Total=Slips[2*Which+Here].Length()-From;
                // Cars nearest to the ramp go first: that is the order in which they boarded.
                const double D=From+Travel(Total+40,T-(6.5+.95*N),7.5,1.3);
                if (D<From+Total) Pose=Ashore(Here,D,FMath::Lerp(Quay*Y,1.8,FMath::SmoothStep(-5.,13.,D)),true);
            }
            else if (bUsed)
            {
                const int32 N=Rank(Here);
                const double Far=Slips[2*Which+Here].Length(), To=QueueD(N), Run=Travel(Far-To,FerryGone[Which]-10-4.*N,8,1.2);
                if (Run>0) Pose=Ashore(Here,Far-Run,QueueSide(N),false);
            }
            Cars.Put(Slot,Pose);
        }
        for (int32 J=0;J<DeckPeople;++J)
        {
            const int32 Slot=Which*PeoplePerFerry+Set*DeckPeople+J;
            FTransform Pose=Away;
            float Pace=0;
            const uint32 Id=uint32(Voyage*557+Which*71+J*29+3);
            const bool bUsed=Chance(Id)<Load && (QualityLevel>0 || J%3==0);
            const double Side=J%2 ? 1 : -1, X=-17+34*Chance(Id+1), Y=Side*5.5, Near=5+.75*J, Out=5.5+.8*Chance(Id+2);
            const double Speed=1.45+.35*Chance(Id+3);
            if (bUsed && Part==0)
            {
                if (!bDock) Pose=OnDeck(X,Y,1.95,Side*90+60*(Chance(Id+4)-.5));
                else
                {
                    const double To=Quay*X-Edge, Run=Travel(Near-To,T-36-.45*J,Speed,1.5), D=Near-Run;
                    Pace=Run>0 && Run<Near-To-.05 ? 1 : 0;
                    Pose=Ashore(Here,D,FMath::Lerp(Quay*Y,Side*Out,FMath::SmoothStep(-4.,5.,D)),false);
                }
            }
            else if (bUsed && Part==1) Pose=Ashore(1-Here,Near,Side*Out,false);
            else if (bUsed && bDock)
            {
                const double From=Quay*X-Edge, D=From+Travel(150,T-5-.35*J,Speed,1.5);
                Pace=D>From+.02 ? 1 : 0;
                if (D<75) Pose=Ashore(Here,D,FMath::Lerp(Quay*Y,Side*Out,FMath::SmoothStep(-4.,5.,D)),true);
            }
            else if (bUsed)
            {
                const double Run=Travel(75-Near,FerryGone[Which]-5-5.*J,Speed,1.5);
                Pace=Run>0 && Run<75-Near-.05 ? 1 : 0;
                if (Run>0) Pose=Ashore(Here,75-Run,Side*Out,false);
            }
            People.Put(Slot,Pose,Pace);
        }
    }
    for (int32 J=0;J<10;++J)       // passengers at the rail of the upper deck
        People.Put(Which*PeoplePerFerry+Sets*DeckPeople+J,bLate && J>2 ? Away :
            OnDeck((J%2 ? 1 : -1)*(8+6.5*Chance(J*5+Which)),(J%4<2 ? 1 : -1)*7.35,5.28,(J%4<2 ? 90 : -90)+50*(Chance(J+9)-.5)),0);
}

void AHarborController::PresentCity()
{
    if (!bCityReady) return;
    CityQuality();
    const Harbor::World& W=WorldState;
    const FVector Eye=Camera207->GetActorLocation()*.01;
    const double Sun=Harbor::sunElevation(Sim.clock,Sim.day)/Harbor::Rad;
    const double Dark=FMath::Clamp(1-FMath::SmoothStep(-7.,2.,Sun)+.5*Sim.fog,0.,1.);
    if (Sim.time<CityTime || Sim.time>CityTime+30)  // a new or loaded voyage: both queues already stand there
        for (int32 I=0;I<2;++I) { FerryGone[I]=1e6; FerryWait[I]=W.cwait[I ? 8 : 1]; }

    // Vessels ride the same waves as the ship, the long ones hardly at all.
    for (int32 K=0;K<Harbor::MaxCivil;++K)
    {
        const double L=Harbor::CivilLength[K], Ease=FMath::Clamp(18./L,0.,1.);
        const double C=FMath::Cos(W.cyaw[K]), S=FMath::Sin(W.cyaw[K]);
        const double Mid=Harbor::waveAt(Sim,W.cx[K],W.cy[K]);
        const double Fore=Harbor::waveAt(Sim,W.cx[K]+.35*L*C,W.cy[K]+.35*L*S);
        const double Beam=Harbor::waveAt(Sim,W.cx[K]-2*S,W.cy[K]+2*C);
        const double Wind=Harbor::windSpeed(Sim), Off=Harbor::wrapPi(Sim.windFrom-W.cyaw[K]);
        const bool bYacht=K==2 || K==5;
        const double Heel=bYacht ? -FMath::Clamp(Wind*1.5,0.,16.)*FMath::Sin(Off)*(W.cu[K]>.5) : 0;
        const FRotator Pose(FMath::Atan2(Fore-Mid,.35*L)/Harbor::Rad*Ease,W.cyaw[K]/Harbor::Rad,
                            -FMath::Atan2(Beam-Mid,2.)/Harbor::Rad*Ease*.6+Heel);
        const FVector At(W.cx[K],W.cy[K],Harbor::cityFerry(K) ? .12*FMath::Sin(Sim.time*.7+K) : Mid*Ease);
        CivilParts[K]->SetWorldLocationAndRotation(At*100,Harbor::cityFerry(K) ? FRotator(0,Pose.Yaw,0) : Pose);
        if (K==5) CivilParts[K]->SetWorldScale3D(FVector(.82));
        if (bYacht)
        {
            UStaticMeshComponent* Cloth=Sails[K==2 ? 0 : 1];
            Cloth->SetVisibility(W.cu[K]>.3);
            Cloth->SetWorldLocationAndRotation(At*100,Pose);
            const double Size=K==5 ? .82 : 1;
            Cloth->SetWorldScale3D(FVector(Size,FMath::Sin(Off)>0 ? -Size : Size,Size));      // the belly lies to leeward
        }
        CivilLights[K]->SetWorldLocation((At+FVector(0,0,L>40 ? 16 : 5))*100);
        CivilLights[K]->SetIntensity(float(Dark)*(Harbor::bigShip(K) ? 1.5e5f : Harbor::cityFerry(K) ? 6.e4f : 1.2e4f));
    }
    for (int32 I=0;I<2;++I) PresentFerry(I);

    const int32 First=2*CarsPerFerry;
    const double Busy=Sim.clock<330 || Sim.clock>1380 ? .3 : 1;
    for (int32 I=0;I<MaxTraffic;++I)
    {
        FTransform Pose=Away;
        const FCityPath& Path=Drives[(I*7)%Drives.Num()];
        const double L=Path.Length();
        if (I<MaxTraffic*(.35+.22*QualityLevel)*Busy && L>60)
        {
            const bool bBack=I%2==1;
            const double V=9.5+3.5*Chance(I*3+1), S=FMath::Fmod(Sim.time*V+L*Chance(I*13+7),L), D=bBack ? L-S : S;
            const FVector2D At=Path.At(D), Way=Path.Way(D)*(bBack ? -1 : 1);
            Pose=FTransform(FRotator(0,FMath::Atan2(Way.Y,Way.X)/Harbor::Rad,0),FVector(At.X-Way.Y*1.75,At.Y+Way.X*1.75,Street+.14)*100);
        }
        Cars.Put(First+I,Pose);
    }
    Cars.Show();

    const double Stroll=(Sun>-3 ? 1. : Sim.clock>300 && Sim.clock<1380 ? .4 : .06)*(1-.75*Harbor::rainOf(Sim))*(Sim.sea>7 ? .35 : 1.)*(Harbor::seasonOf(Sim)==3 ? .5 : 1.);
    for (int32 I=0;I<MaxWalkers;++I)
    {
        FTransform Pose=Away;
        // Two out of five walk on the moles and the promenade by the entrance, close to the fairway.
        const FCityPath& Path=Walks[(I*11+I/Walks.Num())%Walks.Num()];
        const double L=Path.Length();
        if (I<MaxWalkers*(.25+.25*QualityLevel)*Stroll && L>5)
        {
            const double V=1.15+.4*Chance(I*5+2), Turn=FMath::Fmod(Sim.time*V/L+2*Chance(I*17+1),2.);
            const bool bBack=Turn>1;
            const double D=L*(bBack ? 2-Turn : Turn), Side=1.6*(Chance(I*19+4)-.5);
            const FVector2D At=Path.At(D), Way=Path.Way(D)*(bBack ? -1 : 1);
            Pose=FTransform(FRotator(0,FMath::Atan2(Way.Y,Way.X)/Harbor::Rad,0),FVector(At.X-Way.Y*Side,At.Y+Way.X*Side,Street+.2)*100);
        }
        People.Put(2*PeoplePerFerry+I,Pose,1);
    }
    People.Show();

    // The beach: the number of visitors comes from the shared world, the rest is their furniture.
    const int32 Season=Harbor::seasonOf(Sim);
    const int32 Guests=FMath::Min(MaxBathers,Harbor::beachCount(Sim,QualityLevel)*(QualityLevel>1 ? 5 : 2));
    auto Sand=[&](int32 I)
    {
        const double Along=1120*FMath::Pow(Chance(I*31+8),1.5), Edge=BeachLine[FMath::Clamp(int32(Along/12),0,BeachLine.Num()-1)];
        return FVector(Edge-9-26*Chance(I*37+9),-930-Along,2.12);
    };
    if (PeopleCount!=Guests)
    {
        PeopleCount=Guests;
        for (auto& Group : BeachGroups) Group->ClearInstances();
        if (Season==1)
            for (int32 I=0;I<Guests;I+=3)
            {
                const FVector At=Sand(I);
                const int32 Tint=Mix(I*3)%4;
                if (Mix(I)%7==0) BeachGroups[8]->AddInstance(FTransform(FRotator(0,20*Chance(I)-10,0),At*100),true);
                else BeachGroups[Tint]->AddInstance(FTransform(FRotator(0,360*Chance(I+2),0),At*100),true);
                if (Mix(I+50)%5<3) BeachGroups[4+(Tint+1)%4]->AddInstance(FTransform(FRotator(0,90+50*(Chance(I+3)-.5),0),(At+FVector(-1.9,0,0))*100),true);
            }
        for (int32 I=0;I<MaxBathers;++I)
        {
            FTransform Pose=Away;
            if (I<Guests)
            {
                const FVector Spot=Sand(I-I%3);
                const double A=2*Harbor::Pi*Chance(I*41);
                const FVector At=Spot+FVector(FMath::Cos(A),FMath::Sin(A),0)*(1.1+.8*Chance(I*43));
                // Sunbathers lie on their backs beside the parasol, the others stand about.
                if (Season==1 && I%3==1) Pose=FTransform(FRotator(90,360*Chance(I*47),0),(At+FVector(0,0,.16))*100);
                else Pose=FTransform(FRotator(0,360*Chance(I*53),0),At*100);
            }
            Bathers.Put(I,Pose,0);
        }
        Bathers.Show();
        BeachUpdate=-1;
    }
    if (Guests && Sim.time>=BeachUpdate)
    {
        // Every fourth guest walks along the water, some wade in it.
        BeachUpdate=Sim.time+1./30;
        for (int32 I=0;I<Guests;I+=4)
        {
            const double Run=FMath::Fmod(Sim.time*(1.+.5*Chance(I*61))+2200*Chance(I*59),2200.);
            const bool bBack=Run>1100;
            const double Along=bBack ? 2200-Run : Run, F=FMath::Clamp(Along/12,0.,BeachLine.Num()-1.01);
            const double Edge=FMath::Lerp(BeachLine[int32(F)],BeachLine[int32(F)+1],FMath::Frac(F)), Off=(Season==1 ? 5 : 2)+8.5*Chance(I*67);
            Bathers.Put(I,FTransform(FRotator(0,bBack ? 90 : -90,0),FVector(Edge+Off,-930-Along,2.1-.147*Off)*100),1);
        }
        Bathers.Show();
    }

    // Gulls: body and two wings. A resting bird folds them.
    const int32 Birds=Harbor::visibleGulls(Sim,QualityLevel);
    TArray<FTransform> Pose[3];
    for (auto& P : Pose) P.Init(Away,Harbor::MaxBirds);
    for (int32 I=0;I<Birds;++I)
    {
        const bool bRest=W.bmode[I]>=1;
        const double Yaw=bRest ? FMath::Fmod(I*97.,360.) : FMath::Atan2(W.bvy[I],W.bvx[I])/Harbor::Rad;
        const double Speed=FMath::Max(3.,Harbor::norm2d(W.bvx[I],W.bvy[I]));
        const FRotator Body(bRest ? 0 : FMath::Clamp(FMath::Atan2(W.bvz[I],Speed)/Harbor::Rad,-25.,25.),Yaw,0);
        const FVector At(W.bx[I],W.by[I],W.bz[I]+(bRest ? .04 : 0)+(bRest || W.bflap[I]==0 ? 0 : -.05*FMath::Sin(W.bflap[I])));
        const FVector Size(1.3);
        Pose[0][I]=FTransform(Body,At*100,Size);
        const double Beat=FMath::Sin(W.bflap[I]);
        for (int32 Side=0;Side<2;++Side)
        {
            const double Sign=Side ? 1 : -1;
            const FRotator Wing=bRest ? FRotator(0,Sign*68,Sign*12) : FRotator(0,0,-Sign*(9+30*Beat));
            Pose[1+Side][I]=FTransform(Body.Quaternion()*Wing.Quaternion(),(At+Body.RotateVector(FVector(.04,Sign*.07,.06)*1.3))*100,
                                       bRest ? FVector(.8,.62,1)*1.3 : Size);
        }
    }
    for (int32 I=0;I<3;++I) GullParts[I]->BatchUpdateInstancesTransforms(0,Pose[I],true,true,false);
    for (int32 I=0;I<SwanAt.Num();++I)
    {
        const double A=Sim.time*.02+I*2.4;
        const FVector2D P=SwanAt[I]+FVector2D(FMath::Cos(A),FMath::Sin(A))*3.;
        Swans->UpdateInstanceTransform(I,FTransform(FRotator(0,A/Harbor::Rad+90,0),FVector(P.X,P.Y,Harbor::waveAt(Sim,P.X,P.Y))*100),true,I==SwanAt.Num()-1,false);
    }
    for (int32 I=0;I<BuoyParts.Num();++I)
    {
        const FVector& B=BuoyAt[I];
        const double Z=Harbor::waveAt(Sim,B.X,B.Y);
        BuoyParts[I]->SetWorldLocationAndRotation(FVector(B.X,B.Y,Z)*100,FRotator(3.5*Sim.sea*.3*FMath::Sin(Sim.time*1.3+I),40*I,3.5*Sim.sea*.3*FMath::Cos(Sim.time*1.1+2*I)));
    }
    PresentLights(Eye,Dark);
    CityTime=Sim.time;
}

void AHarborController::PresentLights(const FVector& Eye,double Dark)
{
    const Harbor::World& W=WorldState;
    TArray<FTransform> Lit[3];
    auto Spark=[&](int32 Tint,FVector At,double Size)
    {
        const double D=FVector::Dist(At,Eye);
        if (D<9000) Lit[Tint].Add(FTransform(FRotator::ZeroRotator,At*100,FVector(FMath::Max(Size,D*.00135)*(.35+.65*Dark))));
    };
    if (Dark>.05)
    {
        for (const FCitySpark& S : Sparks)
            if (FMath::Fmod(Sim.time+S.Shift,S.Period)<S.On) Spark(S.Tint,S.At,.3);
        for (int32 K=0;K<Harbor::MaxCivil;++K)
        {
            // Navigation lights: red to port, green to starboard, each seen only from its own side.
            const FRotator Heading(0,W.cyaw[K]/Harbor::Rad,0);
            const FVector At(W.cx[K],W.cy[K],0), Seen=Heading.UnrotateVector(Eye-At);
            const double L=Harbor::CivilLength[K], B=FMath::Clamp(L*.078,1.5,11.6), H=L>60 ? 15 : L>40 ? 11 : 3.2;
            const double Bow=Harbor::cityFerry(K) && W.cdir[K]<0 ? -1 : 1;
            const double Angle=FMath::Atan2(Seen.Y*Bow,Seen.X*Bow)/Harbor::Rad;
            if (Angle>-112.5 && Angle<2) Spark(0,At+Heading.RotateVector(FVector(.15*L,-B*Bow,H)),.3);
            if (Angle<112.5 && Angle>-2) Spark(1,At+Heading.RotateVector(FVector(.15*L,B*Bow,H)),.3);
            if (FMath::Abs(Angle)<112.5) Spark(2,At+Heading.RotateVector(FVector(Harbor::cityFerry(K) ? 0 : .3*L*(L>60 ? -1 : 1),0,H+(L>60 ? 13 : L>40 ? 7 : 2.4))),.35);
            else Spark(2,At+Heading.RotateVector(FVector(-.49*L*Bow,0,.55*H)),.3);
        }
    }
    for (int32 I=0;I<3;++I)
    {
        auto* Group=SparkGroups[I].Get();
        if (Group->GetInstanceCount()!=Lit[I].Num())
        {
            Group->ClearInstances();
            if (Lit[I].Num()) Group->AddInstances(Lit[I],false,true);
        }
        else if (Lit[I].Num()) Group->BatchUpdateInstancesTransforms(0,Lit[I],true,true,true);
    }
    // Świnoujście lighthouse: occulting every 5 s. The lens is fixed, so there is no turning beam.
    const bool bOn=FMath::Fmod(Sim.time,5.)<4;
    const double D=FVector::Dist(FVector(-1547,260,63.2),Eye);
    LanternGlow->SetVisibility(bOn && Dark>.03);
    LanternGlow->SetWorldScale3D(FVector(FMath::Clamp(FMath::Max(4.3,D*.0062)*(.4+.6*Dark),.6,40.)));

    // A few real lights travel with the camera to the nearest street lamps.
    if (FVector::DistSquared2D(Eye,LampEye)>144 || Dark<=.05)
    {
        LampEye=Eye;
        TArray<FVector4> Near;
        if (Dark>.05)
            for (const FVector4& L : CityLamps) if (FVector::DistSquared2D(FVector(L),Eye)<360000) Near.Add(L);
        Near.Sort([&Eye](const FVector4& A,const FVector4& B){ return FVector::DistSquared2D(FVector(A),Eye)<FVector::DistSquared2D(FVector(B),Eye); });
        const int32 Most=QualityLevel ? 4*QualityLevel : 2;
        for (int32 I=0;I<LampLights.Num();++I)
        {
            const bool bUse=I<Near.Num() && I<Most;
            LampLights[I]->SetVisibility(bUse);
            if (!bUse) continue;
            LampLights[I]->SetWorldLocation(FVector(Near[I])*100);
            LampLights[I]->SetAttenuationRadius(Near[I].W>0 ? 6000.f : 2200.f);
            LampPower.SetNum(LampLights.Num());
            LampPower[I]=Near[I].W>0 ? 2600.f : 260.f;
        }
    }
    for (int32 I=0;I<LampLights.Num();++I) if (LampPower.IsValidIndex(I)) LampLights[I]->SetIntensity(LampPower[I]*float(Dark));
}

// -CityReview: fixed cameras around the town for visual checks, one picture each.
// -Shots=0,3,5 limits the run, so several runs can share the work.
void AHarborController::CityReviewStep(float Dt)
{
    struct FView { const TCHAR* Name; FVector Eye,At; float Fov; double Clock,Sea,Day; int32 Ferry; };
    static const FView Views[]={
        {TEXT("01_Mlyny"),{-345,-62,7},{-424,-170,7},50,760,2,190,0},
        {TEXT("02_BielikWarszow"),{-2618,-928,10},{-2704,-868,3},55,700,2,190,1},
        {TEXT("03_BielikUznam"),{-2596,-1500,13},{-2533,-1590,2},58,720,2,190,2},
        {TEXT("04_BielikRzeka"),{-2560,-1060,9},{-2640,-1150,5},55,820,3,190,3},
        {TEXT("05_Plaza"),{-790,-985,6},{-880,-1090,1},55,800,2,190,0},
        {TEXT("06_Latarnia"),{-1330,70,7},{-1547,260,31},58,1080,2,190,0},
        {TEXT("07_Warszow"),{-1760,-190,15},{-2090,60,12},62,880,3,190,0},
        {TEXT("08_Uznam"),{-2330,-760,9},{-2520,-1260,12},58,700,2,190,0},
        {TEXT("09_LatarniaNoc"),{-980,90,9},{-1547,230,30},60,1362,3,190,0},
        {TEXT("10_BielikNoc"),{-2600,-930,9},{-2704,-868,4},58,1290,2,190,1},
        {TEXT("11_Kontenerowiec"),{0,0,0},{0,0,0},58,900,3,190,4},
        {TEXT("12_Marina"),{-1815,-395,8},{-1925,-415,3},60,690,2,190,0},
        {TEXT("13_Promenada"),{-1180,60,10},{-1060,-160,4},58,650,2,190,0},
        {TEXT("14_WejscieZMorza"),{330,-225,9},{-420,-60,8},50,1000,3,190,0},
        {TEXT("15_Jesien"),{-1250,60,9},{-1500,-300,10},60,960,4,290,0},
        {TEXT("16_Ladowanie"),{-2672,-861,7},{-2699,-851,2},70,700,2,190,5},
        {TEXT("17_PlazaSztorm"),{-805,-1120,6},{-780,-1350,0},62,780,10,190,0},
        {TEXT("18_PlazaPrzyboj"),{-805,-1120,6},{-780,-1350,0},62,780,5,190,0},
        {TEXT("19_MlynySztorm"),{-345,-62,9},{-424,-170,5},60,780,10,190,0},
        {TEXT("20_MorzeSztorm"),{2500,-900,9},{2800,-1300,0},65,780,10,190,0},
        {TEXT("21_PlazaZMorza"),{-430,-1500,14},{-900,-1560,8},60,780,2,190,0},
        {TEXT("22_PlazaZGory"),{-520,-1250,150},{-980,-1650,0},62,780,8,190,0},
        {TEXT("23_Morze5"),{2500,-900,9},{2800,-1300,0},65,780,5,190,0},
        // The ship itself: eye and target are relative to it, ahead and to starboard.
        {TEXT("24_OkretSztorm"),{44,30,6},{4,0,4},52,780,9,190,6},
        {TEXT("25_OkretDziob"),{30,-17,5},{14,0,3},55,780,7,190,6},
        {TEXT("26_OkretMorze4"),{-50,38,11},{0,0,5},50,900,4,190,6},
        {TEXT("27_OkretBurta"),{6,-62,7},{0,0,6},50,900,2,190,6},
        {TEXT("28_CumyRzut"),{23.5,5.6,3.6},{11,-1,2.2},58,760,1,190,101},
        {TEXT("29_CumyPoler"),{21,6.4,3.4},{13,.2,1.9},52,760,1,190,103},
        {TEXT("30_CumyCztery"),{30,9,9},{0,-1,1},58,760,1,190,110},
        {TEXT("31_Pomost"),{9.5,-6.5,9.6},{3.4,0,7.2},48,780,3,190,6},
        {TEXT("32_Tral"),{-27,8.5,6.2},{-14.5,.5,2.6},50,780,3,190,7},
        {TEXT("33_Smiglowiec"),{-34,26,12},{-13,0,15},62,780,4,190,8},
        {TEXT("34_Podjecie"),{-25,10,5},{-15,.6,5.5},56,780,4,190,8},
        {TEXT("35_SmiglowiecBlisko"),{0,19,18},{-14,0,21},50,900,3,190,8},
        {TEXT("36_Mostek"),{5.1,.25,5.75},{8.2,0,5.25},84,780,1,190,9},
        {TEXT("37_MostekTyl"),{7.0,.2,6.0},{4.2,-.3,5.2},84,780,1,190,9},
        {TEXT("38_DziobFala"),{27,-13,4},{14,0,3},58,780,8,190,10},
        {TEXT("39_FalochronFala"),{-458,-232,7},{-432,-168,3},72,780,10,190,0},
        {TEXT("40_ZalogaLato"),{-12.6,7.6,3.0},{-15.0,2.2,2.6},46,780,1,190,7},
        {TEXT("41_ZalogaZima"),{-12.6,7.6,3.0},{-15.0,2.2,2.6},46,720,1,355,7},
        {TEXT("42_CumyZima"),{19.5,5.2,3.1},{14.2,.4,2.2},50,720,1,355,102},
        {TEXT("43_CumyLato"),{19.5,5.2,3.1},{14.2,.4,2.2},50,780,1,190,102}};
    if (CityShots.IsEmpty())
    {
        FString List;
        TArray<FString> Parts;
        if (FParse::Value(FCommandLine::Get(),TEXT("Shots="),List,false)) List.ParseIntoArray(Parts,TEXT(","));
        for (const FString& P : Parts) CityShots.Add(FCString::Atoi(*P)-1);
        if (Parts.IsEmpty()) for (int32 I=0;I<int32(UE_ARRAY_COUNT(Views));++I) CityShots.Add(I);
        CityShot=0;
    }
    if (CityShot>=CityShots.Num()) { FPlatformMisc::RequestExit(false); return; }
    const FView& V=Views[FMath::Clamp(CityShots[CityShot],0,int32(UE_ARRAY_COUNT(Views))-1)];
    if (ReviewClock==0)
    {
        StartAttempt(false,1);
        Harbor::setWeather(Sim,V.Sea);
        Sim.sea=Sim.seaGoal;
        Sim.day=V.Day;
        Harbor::setClock(Sim,V.Clock);
        bClean=true;
        Harbor::World& W=WorldState;
        auto Dock=[&W](int32 K,int32 Side,double Wait)
        {
            const double Leg=Side ? Harbor::RouteCount[K]-1 : 0;
            W.cx[K]=Harbor::routeX(K,Leg); W.cy[K]=Harbor::routeY(K,Leg); W.cyaw[K]=(Side ? Harbor::SlipEast : Harbor::SlipWest[K==1 ? 0 : 1])*Harbor::Rad;
            W.cdir[K]=Side ? -1 : 1; W.cleg[K]=Leg+W.cdir[K]; W.cwait[K]=Wait; W.cu[K]=0;
        };
        if (V.Ferry==1) { Dock(1,1,84); Dock(8,0,60); }
        if (V.Ferry==2) { Dock(1,0,55); Dock(8,0,86); }
        if (V.Ferry==3) { Dock(1,0,0); W.cwait[1]=0; W.cx[1]=-2650; W.cy[1]=-1150; W.cleg[1]=4; W.cyaw[1]=105*Harbor::Rad; W.cu[1]=5.4; }
        if (V.Ferry>=6 && V.Ferry<100) { Sim.x=2500; Sim.y=-900; Sim.yaw=Sim.windFrom+.35; Sim.u=6.5; Sim.portCmd=Sim.stbdCmd=Sim.port=Sim.stbd=.75; }
        if (V.Ferry>=100)
        {
            StartAttempt(false,0);
            Harbor::setClock(Sim,V.Clock);
            Sim.day=V.Day;
            bClean=true;
            Sim.x=0; Sim.y=-4.6; Sim.yaw=0; Sim.u=0;
            Harbor::sendLines(Sim);
        }
        if (V.Ferry==9) ViewIndex=4;
        if (V.Ferry==7) { Sim.u=3; Sim.portCmd=Sim.stbdCmd=.3; Sim.gear=Harbor::GearDeploying; Sim.gearOut=.2; }
        if (V.Ferry==8)
        {
            Sim.mission=8; Sim.u=2.5; Sim.portCmd=Sim.stbdCmd=.3; CampaignId=7;
            Campaign.stage=4; Campaign.heliX=Harbor::pointX(Sim,-14,0); Campaign.heliY=Harbor::pointY(Sim,-14,0); Campaign.heliZ=20;
            Campaign.heliYaw=Sim.yaw; Campaign.hoist=CityShots[CityShot]==32 ? 5 : 22;
        }
        if (V.Ferry==5) { Dock(8,1,54); Dock(1,1,60); }
    }
    ReviewEye=V.Eye; ReviewAt=V.At; ReviewFov=V.Fov;
    if (V.Ferry==4)
    {
        const double C=FMath::Cos(WorldState.cyaw[6]),S=FMath::Sin(WorldState.cyaw[6]);
        ReviewAt=FVector(WorldState.cx[6],WorldState.cy[6],8);
        ReviewEye=ReviewAt+FVector(105*C+95*S,105*S-95*C,4);
    }
    if (V.Ferry>=6 && V.Ferry<100)
    {
        const double C=FMath::Cos(Sim.yaw),S=FMath::Sin(Sim.yaw);
        auto Beside=[&](const FVector& P) { return FVector(Sim.x+P.X*C-P.Y*S,Sim.y+P.X*S+P.Y*C,P.Z); };
        ReviewEye=Beside(V.Eye); ReviewAt=Beside(V.At);
    }
    ReviewClock+=Dt;
    // The mooring shots wait for their moment: seconds after the order.
    if (V.Ferry>=100 ? Sim.hauling<V.Ferry-100 || ReviewClock<.5 : ReviewClock<(CityShot==0 ? 7.:5.)) return;
    if (V.Ferry==10 && Puffs.Num()<90 && ReviewClock<25) return;        // wait for the bow to fall into a wave
    if (CityShots[CityShot]==38 && ReviewClock<40)                       // wait for a sea to hit the stones
    {
        int32 Near=0;
        for (const FSprayPuff& P : Puffs) Near+=P.At.Z>3 && FVector::DistSquared2D(P.At,ReviewAt)<FMath::Square(45.);
        if (Near<14) return;
    }
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("City_%s.png"),V.Name),false,false,false);
    ++CityShot;
    ReviewClock=0;
}
