#include "HarborGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UnrealClient.h"

namespace
{
UMaterialInstanceDynamic* BalticMaterial(UObject* Outer, const TCHAR* Name)
{
    UMaterialInterface* Parent=LoadObject<UMaterialInterface>(nullptr,Name);
    checkf(Parent,TEXT("Missing Baltic material %s"),Name);
    return UMaterialInstanceDynamic::Create(Parent,Outer);
}

UPointLightComponent* Practical(AActor* Parent,FVector At,FColor Tint,float Radius)
{
    auto* Light=NewObject<UPointLightComponent>(Parent);
    Light->SetupAttachment(Parent->GetRootComponent());
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetRelativeLocation(At*100.);
    Light->SetCastShadows(false);
    Light->IntensityUnits=ELightUnits::Candelas;
    Light->SetLightColor(Tint);
    Light->SetAttenuationRadius(Radius*100);
    Light->SetIntensity(0);
    Light->RegisterComponent();
    return Light;
}
}

void AHarborController::BuildBaltic()
{
    AActor* Air=GetWorld()->SpawnActor<AActor>();
    USceneComponent* Root=NewObject<USceneComponent>(Air);
    Air->SetRootComponent(Root);
    Root->RegisterComponent();
    WaterMat=BalticMaterial(Air,TEXT("/Game/Baltic/M_Sea"));
    SkyMat=BalticMaterial(Air,TEXT("/Game/Baltic/M_Sky"));
    RainMat=BalticMaterial(Air,TEXT("/Game/Baltic/M_Rain"));

    SkyDome=NewObject<UStaticMeshComponent>(Air);
    SkyDome->SetupAttachment(Root);
    SkyDome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    SkyDome->SetWorldScale3D(FVector(64000));
    SkyDome->SetMaterial(0,SkyMat);
    SkyDome->SetCastShadow(false);
    SkyDome->SetAffectDistanceFieldLighting(false);
    SkyDome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SkyDome->bVisibleInRayTracing=false;
    SkyDome->RegisterComponent();

    // Physical atmosphere with two lights: the sun and the moon. Colours at dusk, the horizon
    // haze and the light on the hull all come from the same model.
    Atmosphere=NewObject<USkyAtmosphereComponent>(Air);
    Atmosphere->SetupAttachment(Root);
    Atmosphere->AerialPespectiveViewDistanceScale=.75f;
    Atmosphere->RegisterComponent();
    Clouds=NewObject<UVolumetricCloudComponent>(Air);
    Clouds->SetupAttachment(Root);
    CloudMat=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst")),Air);
    Clouds->SetMaterial(CloudMat);
    Clouds->LayerBottomAltitude=2.2f;
    Clouds->LayerHeight=6.5f;
    Clouds->TracingMaxDistance=60;
    Clouds->RegisterComponent();
    auto* Fill=NewObject<USkyLightComponent>(Air);
    Fill->SetupAttachment(Root);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->bRealTimeCapture=true;
    // The sea below the horizon returns little light. Without this the hull glows from underneath.
    Fill->bLowerHemisphereIsBlack=true;
    Fill->LowerHemisphereColor=FLinearColor(.030f,.044f,.046f);
    Fill->Intensity=1.3f;
    Fill->RegisterComponent();
    if (auto* Key=Cast<UDirectionalLightComponent>(Suns[0].Get()))
    {
        Key->DynamicShadowDistanceMovableLight=22000;
        Key->SetLightSourceAngle(.54f);
        Key->SetAtmosphereSunLight(true);
        Key->SetAtmosphereSunLightIndex(0);
        Key->bCastCloudShadows=true;
        Key->CloudShadowStrength=.7f;
        Key->CloudShadowExtent=12;
        Key->MarkRenderStateDirty();
    }
    if (auto* Moon=Cast<UDirectionalLightComponent>(Suns[1].Get()))
    {
        Moon->SetLightSourceAngle(.54f);
        Moon->SetAtmosphereSunLight(true);
        Moon->SetAtmosphereSunLightIndex(1);
    }

    Grade=NewObject<UPostProcessComponent>(Air);
    Grade->SetupAttachment(Root);
    Grade->bUnbound=true;
    FPostProcessSettings& P=Grade->Settings;
    // The eye adapts, but only inside limits set every frame for the time of day.
    P.bOverride_AutoExposureMethod=P.bOverride_AutoExposureApplyPhysicalCameraExposure=P.bOverride_AutoExposureBias=true;
    P.bOverride_AutoExposureMinBrightness=P.bOverride_AutoExposureMaxBrightness=true;
    P.bOverride_AutoExposureSpeedUp=P.bOverride_AutoExposureSpeedDown=true;
    P.AutoExposureMethod=AEM_Histogram;
    P.AutoExposureApplyPhysicalCameraExposure=false;
    P.AutoExposureBias=.35f;
    P.AutoExposureMinBrightness=P.AutoExposureMaxBrightness=1;
    P.AutoExposureSpeedUp=2.2f;
    P.AutoExposureSpeedDown=1.4f;
    P.bOverride_BloomIntensity=P.bOverride_VignetteIntensity=P.bOverride_ColorGainShadows=P.bOverride_ColorContrast=true;
    P.BloomIntensity=.42f;
    P.VignetteIntensity=.28f;
    P.ColorGainShadows=FVector4(.95,1.,1.04,1.);
    P.ColorContrast=FVector4(1.,1.,1.,1.04);
    P.bOverride_LumenReflectionQuality=true;
    P.LumenReflectionQuality=1.35f;
    Grade->RegisterComponent();

    RainCards=NewObject<UInstancedStaticMeshComponent>(Air);
    RainCards->SetupAttachment(Root);
    RainCards->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
    RainCards->SetMaterial(0,RainMat);
    RainCards->SetBoundsScale(3);
    RainCards->SetCastShadow(false);
    RainCards->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RainCards->RegisterComponent();
}

void AHarborController::UpdateBaltic()
{
    const FVector Camera=Camera207->GetActorLocation();
    SkyDome->SetWorldLocation(Camera);
    const double Alt=bMenu?.115:Harbor::sunElevation(Sim.clock,Sim.day);
    const double Az=bMenu?1.69:Harbor::sunAzimuth(Sim.clock,Sim.day);
    const FVector Sun=FRotator(Alt/Harbor::Rad,Az/Harbor::Rad,0).Vector();
    const float Day=FMath::SmoothStep(-.16f,.12f,float(Alt));
    const float Dusk=1-FMath::SmoothStep(0.f,.235f,float(FMath::Abs(Alt-.025)));
    const float Cloud=bMenu?.33f:FMath::Clamp(float(Harbor::cloudOf(Sim)),.08f,1.f);
    const float Shade=1.f-Day;
    const float Mist=Sim.voyage?float(Sim.fog):.05f;
    const FLinearColor Weather(Day,Dusk,Cloud);
    const FLinearColor Sea(bMenu?.12f:float(Sim.sea*.1),bMenu?0.f:float(Sim.u),Mist);
    PresentOcean();
    const FLinearColor Ship(float(Sim.x),float(Sim.y),float(Sim.heave));
    const FLinearColor Bow(float(FMath::Cos(Sim.yaw)),float(FMath::Sin(Sim.yaw)),0);
    for (auto* M : {WaterMat.Get(),SkyMat.Get()})
    {
        M->SetVectorParameterValue(TEXT("SunDir"),FLinearColor(Sun.X,Sun.Y,Sun.Z));
        M->SetVectorParameterValue(TEXT("Weather"),Weather);
        M->SetVectorParameterValue(TEXT("SeaState"),Sea);
    }
    WaterMat->SetVectorParameterValue(TEXT("ShipPos"),Ship);
    WaterMat->SetVectorParameterValue(TEXT("BowDir"),Bow);
    for (const auto& Pair : Paints)
    {
        auto* M=Pair.Value.Get();
        M->SetVectorParameterValue(TEXT("Weather"),Weather);
        if ((Pair.Key>>24)==1 || (Pair.Key>>24)==2)
        {
            M->SetVectorParameterValue(TEXT("ShipPos"),Ship);
            M->SetVectorParameterValue(TEXT("BowDir"),Bow);
        }
    }
    if (CityMat) CityMat->SetVectorParameterValue(TEXT("Weather"),Weather);
    // The renderer reddens and dims the sun through the atmosphere, so its own colour stays white.
    const FVector Moon=FVector(-.39,-.89,.42).GetSafeNormal();
    Suns[0]->SetWorldRotation((-Sun).Rotation());
    Suns[0]->SetIntensity(Alt>-.12 ? 8.5f*(1-.72f*FMath::SmoothStep(.55f,1.f,Cloud)) : 0.f);
    Suns[0]->SetLightColor(FLinearColor(1,.965f,.92f));
    Suns[0]->SetCastShadows(Alt>-.02);
    Suns[1]->SetWorldRotation((-Moon).Rotation());
    Suns[1]->SetIntensity(.085f*Shade*Shade*(1-.75f*Cloud));
    Suns[1]->SetLightColor(FLinearColor(.62f,.77f,1));
    const float Storm=FMath::SmoothStep(.52f,1.f,Cloud);
    if (FMath::Abs(Cloud-ShownCloud)>.004f || FMath::Abs(Storm-ShownStorm)>.004f)
    {
        ShownCloud=Cloud;
        ShownStorm=Storm;
        CloudMat->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),FMath::Lerp(-.42f,.34f,Cloud));
        CloudMat->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),FMath::Lerp(.0065f,.016f,Storm));
        CloudMat->SetVectorParameterValue(TEXT("Cloud_AlbedoColor"),FLinearColor(.98f,.98f,.98f,.5f)*FMath::Lerp(1.f,.86f,Storm));
    }
    // Exposure window: daylight, golden hour, night, and the darker bridge room.
    const float Open=FMath::Lerp(.030f,FMath::Lerp(1.15f,.55f,Storm),FMath::SmoothStep(-.10f,.30f,float(Alt)));
    Grade->Settings.AutoExposureMinBrightness=Open*.62f;
    Grade->Settings.AutoExposureMaxBrightness=Open*1.7f;
    Grade->Settings.AutoExposureBias=FMath::Lerp(-.35f,.35f,Day);
    if (FogLayer)
    {
        const float Vis=Sim.voyage?float(Harbor::visibility(Sim)):15000.f;
        FogLayer->SetFogDensity(.0042f*FMath::Clamp(22000.f/Vis,1.f,16.f));
        FogLayer->SetStartDistance(FMath::Min(11000.f,.9f*Vis));
        // Colour comes from the atmosphere; a little extra lifts sea fog and rain at night.
        FogLayer->SetFogInscatteringColor(FLinearColor(.004f,.007f,.011f)*(1+2*Mist)+FLinearColor(.17f,.19f,.20f)*Day*(1-.45f*Storm)*(1-.6f*Dusk));
        FogLayer->SetSkyAtmosphereAmbientContributionColorScale(FMath::Lerp(FLinearColor(1.15f,1.08f,1.f),FLinearColor(1.12f,.92f,.76f),Storm));
    }
    const float Night=bMenu?.81f:FMath::Max(Shade,.43f*Dusk);
    for (const auto& Lamp : DockLights)
    {
        const bool bActive=Lamp->GetOwner()==(Sim.voyage?Terrain.Get():Stage.Get());
        Lamp->SetIntensity(bActive?460.f*Night:0.f);
    }
    for (const auto& Lamp : DeckLights) Lamp->SetIntensity(12.f*Night);
    if (LeafMat)
        for (auto* M : {LeafMat.Get(),NeedleMat.Get()})
            M->SetScalarParameterValue(TEXT("Wind"),FMath::Clamp(float(Sim.sea)*.09f,.04f,.9f));

    const float Wet=Sim.voyage?float(Harbor::rainOf(Sim)):0.f;
    const bool Snow=Harbor::snowing(Sim);
    const int32 Count=FMath::RoundToInt(Wet*12.f)*(QualityLevel+1)*260;
    if (RainLevel!=Count)
    {
        RainLevel=Count;
        RainCards->ClearInstances();
        FRandomStream Stream(207);
        TArray<FTransform> Instances;
        for (int32 I=0;I<Count;++I)
        {
            const FVector Offset(Stream.FRandRange(-900,900),Stream.FRandRange(-900,900),Stream.FRandRange(10,1360));
            Instances.Emplace(FRotator(0,Stream.FRand()*360,86),Offset,FVector(.010,Stream.FRandRange(.30f,.62f),1));
        }
        if (Count) RainCards->AddInstances(Instances,false);
    }
    RainCards->SetWorldLocation(Camera);
    RainCards->SetWorldScale3D(Snow?FVector(1,1,.48):FVector(1));
    // Streaks lean the way the drops travel: the same slope as Drift in M_Rain.
    const FVector Fall(Harbor::windX(Sim)*19.5,Harbor::windY(Sim)*19.5,-1350);
    RainCards->SetWorldRotation(Snow?FQuat::Identity:FQuat::FindBetweenVectors(-FVector::UpVector,Fall.GetSafeNormal()));
    RainCards->SetVisibility(Count>0 && !InBridge());
    RainMat->SetVectorParameterValue(TEXT("Fall"),FLinearColor(Harbor::windX(Sim)*.039,Harbor::windY(Sim)*.039,Snow?.16:1.));
    RainMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.56f,.71f,.81f)*(.18f+.65f*Day));
    PresentSpray(Day);
}

void AHarborController::BuildQuays(AActor* Parent,bool bCity)
{
    // One instance group per finish, including the repeated trusswork.
    TMap<uint32,UInstancedStaticMeshComponent*> Groups;
    const FColor Iron(56,72,81), Rust(165,76,45), Teal(45,99,110), Zinc(142,154,158);
    const FColor Sodium(255,176,88), Red(255,41,20);
    auto Piece=[&](FVector At,FVector Size,FColor Color,FRotator Angle=FRotator::ZeroRotator)
    {
        auto*& Group=Groups.FindOrAdd(Color.ToPackedARGB());
        if (!Group)
        {
            Group=NewObject<UInstancedStaticMeshComponent>(Parent);
            Group->SetupAttachment(Parent->GetRootComponent());
            Group->SetStaticMesh(UnitBox.Get());
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            const bool bLamp=Color==Sodium || Color==Red;
            Group->SetMaterial(0,Paint(Color,bLamp?6:4));
            Group->SetCastShadow(!bLamp);
            Group->SetCullDistances(280000,338000);
            Group->RegisterComponent();
        }
        Group->AddInstance(FTransform(Angle,At*100,Size));
    };
    auto Beam=[&](FVector A,FVector B,double Width,FColor Color)
    {
        Piece((A+B)*.5,{(B-A).Size(),Width,Width},Color,(B-A).Rotation());
    };
    auto Crane=[&](FVector Foot,double Yaw,double Size)
    {
        auto P=[&](double X,double Y,double Z) { return Foot+FRotator(0,Yaw,0).RotateVector(FVector(X,Y,Z))*Size; };
        for (double Side:{-1.,1.})
        {
            for (double End:{-1.,1.}) Beam(P(End*4,Side*3,0),P(End*1.1,Side,10),.68*Size,Iron);
            Beam(P(-3,Side,10),P(1,Side,19),.38*Size,Rust);
            Beam(P(1,Side,19),P(18,Side,24),.09*Size,Iron);
            Beam(P(1,Side,19),P(-7,Side,11),.1*Size,Iron);
            Beam(P(1,Side,12),P(18,Side,24),.28*Size,Rust);
            Beam(P(1,Side,10),P(18,Side,23),.28*Size,Rust);
            for (int I=0;I<12;++I)
            {
                auto Z=[](int J) { return J%2==0?10.+13.*J/12.:12.+J; };
                Beam(P(1+17.*I/12.,Side,Z(I)),P(1+17.*(I+1)/12.,Side,Z(I+1)),.15*Size,Rust);
            }
        }
        Beam(P(18,0,23),P(18,0,6),.065*Size,Iron);
        Piece(P(18,0,6),FVector(.52,.56,.77)*Size,Iron);
        Piece(P(-1.7,0,10),FVector(10,4,2)*Size,Teal,FRotator(0,Yaw,0));
        Piece(P(.2,0,12.2),FVector(3,3.8,2.4)*Size,Zinc,FRotator(0,Yaw,0));
        Piece(P(.2,0,12.5),FVector(3.1,3.9,.94)*Size,Iron,FRotator(0,Yaw,0));
        Piece(P(18,0,24.3),FVector(.28)*Size,Red);
    };
    auto StreetLight=[&](FVector Base)
    {
        Beam(Base,Base+FVector(0,0,7.1),.115,Iron);
        Beam(Base+FVector(0,0,7.),Base+FVector(0,-1.85,7.43),.12,Iron);
        Piece(Base+FVector(0,-1.91,7.35),{.45,1.15,.21},Sodium);
        DockLights.Add(Practical(Parent,Base+FVector(0,-1.91,6.91),Sodium,24));
    };
    if (!bCity)
    {
        for (int I=-4;I<=4;++I)
        {
            double X=I*23.;
            StreetLight({X+7,5,1.3});
            for (int J=-4;J<=4;++J)
            {
                Piece({X+2*J,12.92,6.5},{1.78,.16,.71},Iron);
                Piece({X+2*J,12.79,6.5},{1.57,.14,.53},(J+I)%4?Sodium:Teal);
                Piece({X+2*J,12.71,6.5},{.07,.08,.56},Iron);
            }
            for (double Side:{-1.,1.})
            {
                Piece({X+Side*9,12.92,4.27},{.35,.27,5.91},Iron);
                Piece({X+Side*3.13,12.74,3.58},{.23,.25,4.62},Zinc);
            }
            for (int J=0;J<10;++J) Piece({X,12.68,1.6+J*.43},{5.97,.062,.047},Zinc);
            for (int J=0;J<3;++J)
                Piece({X-6.7,8.5,2.54+J*2.52},{6.1,2.49,2.5},(J+I)%2?Teal:Rust);
            Piece({X-6.7,9.,5.72},{6.,.12,.08},Iron);
        }
        Crane({-77,34,1.3},-34,1.24);
        Crane({10,38,1.3},-41,.86);
        Crane({54,36,1.3},-87,1.04);
        DeckLights.Add(Practical(Vessel.Get(),{-4.9,0,6.0},Sodium,7));
        DeckLights.Add(Practical(Vessel.Get(),{-13.5,1.6,4.12},FColor(162,200,231),7));
        DeckLights.Add(Practical(Vessel.Get(),{10.3,0,4.6},Sodium,8));
        for (double Side:{-1.,1.})
        {
            DeckLights.Add(Practical(Vessel.Get(),{4.8,Side*2.1,6.5},Sodium,6));
            Block({7.12,Side*3.40,4.9},{.17,.1,.18},Zinc,Vessel.Get())->SetMaterial(0,Paint(Side<0?Red:FColor(38,255,124),6));
        }
        return;
    }
    if (bCityReady) return;         // City.cpp has the real quays, cranes and lamps
    // A row of broadleaf trees behind the quays.
    // The test against the navigation polygon keeps these visual additions on dry land.
    FRandomStream Grove(317);
    for (const auto& Edge : Region.edges)
    {
        if (Edge.x>50 || Edge.x<-3650 || Edge.y<-2350 || Edge.y>640) continue;
        const FVector A(Edge.x,Edge.y,1.55),B(Edge.toX,Edge.toY,1.55);
        const FVector D=(B-A).GetSafeNormal();
        const FVector Inland(-D.Y,D.X,0);
        const double Sign=Harbor::wet(Region,A.X+Inland.X*8,A.Y+Inland.Y*8)?-1.:1.;
        for (double T=3;T<(B-A).Size();T+=Grove.FRandRange(10,26))
        {
            const FVector Base=A+T*D+Inland*Sign*Grove.FRandRange(10,29);
            if (Harbor::wet(Region,Base.X,Base.Y) || Grove.FRand()<.24f) continue;
            const double Height=Grove.FRandRange(6,13);
            PlantTree(Grove.RandRange(0,2),Base-FVector(0,0,.1),Height,Grove.FRandRange(0,360));
        }
    }
    // Dress the existing shoreline. Build towers only on land, never across the channel.
    for (const Harbor::Shore& E : Region.edges)
    {
        if (E.x>-1170 || E.x<-3210 || E.y<-1850 || E.y>440) continue;
        const FVector A(E.x,E.y,1.68),B(E.toX,E.toY,1.68);
        const double L=(B-A).Size();
        if (L<3) continue;
        Beam(A,B,.49,Zinc);
        Beam(A+FVector(0,0,1.23),B+FVector(0,0,1.23),.083,Iron);
        Beam(A+FVector(0,0,.75),B+FVector(0,0,.75),.058,Iron);
        for (double T=0;T<L;T+=4.5)
        {
            const FVector Post=A+(B-A)*(T/L);
            Beam(Post,Post+FVector(0,0,1.23),.095,Iron);
        }
        if (L>25)
        {
            const FVector Stand=(A+B)*.5;
            Beam(Stand,Stand+FVector(0,0,7),.12,Iron);
            Piece(Stand+FVector(0,0,7),{.42,.42,.7},Sodium);
        }
        Beam(A-FVector(0,0,.62),B-FVector(0,0,.62),.56,Iron);
        for (double T=3;T<L;T+=11)
        {
            const FVector Pier=A+(B-A)*(T/L);
            Piece(Pier-FVector(0,0,.4),{.87,.87,2.14},Iron);
            Piece(Pier+FVector(0,0,.77),{.55,.55,.3},Rust);
        }
    }
    FRandomStream Random(631);
    for (int I=0;I<8;++I)
    {
        const double X=-1520.-185*I;
        double Y=0;
        bool bFound=false;
        for (const auto& E : Region.edges)
        {
            if ((E.x>X)==(E.toX>X)) continue;
            const double Cross=E.y+(E.toY-E.y)*(X-E.x)/(E.toX-E.x);
            if (Cross>500 || Cross<-1400) continue;
            if (Harbor::wet(Region,X,Cross-20) && !Harbor::wet(Region,X,Cross+40)) { Y=Cross; bFound=true; break; }
        }
        if (!bFound || Harbor::wet(Region,X,Y+26)) continue;
        Crane({X,Y+26,1.7},-100.+Random.FRandRange(-24,24),1.68+.46*Random.FRand());
        for (int J=-2;J<3;++J)
        {
            double DX=X+J*14;
            if (!Harbor::wet(Region,DX,Y+11)) StreetLight({DX,Y+11,1.74});
            if (Harbor::wet(Region,DX,Y+46)) continue;
            for (int H=0;H<3+J%2;++H)
                Piece({DX,Y+46,3.+H*2.55},{12,2.51,2.51},Random.FRand()>.48?Teal:Rust);
        }
    }
}

void AHarborController::ReviewStep(float Dt)
{
    // Isolated walkthrough for visual regression tests. No campaign or input changes in regular play.
    struct Shot { int Preset; double Clock,Sea,Angle; const TCHAR* Name; };
    static const Shot Views[]={
        {0,0,0,0,TEXT("Start")},{2,780,3,0,TEXT("Port")},{1,1232,4,0,TEXT("Stawa")},
        {7,880,5,82,TEXT("Burta")},{4,890,10,0,TEXT("Sztorm")},{2,1390,4,0,TEXT("Noc")},
        {2,820,2,0,TEXT("Mostek")},{0,0,0,0,TEXT("Basen")},
        {1,879,3,128,TEXT("Dziob")},{2,1220,4,36,TEXT("Rufa")},
        {1,540,3,40,TEXT("Pauza")},{1,540,3,40,TEXT("Ustawienia")},{3,700,2,0,TEXT("Las")},
        {1,760,2,0,TEXT("Dzialko")},{1,760,2,0,TEXT("PokladRufa")},{1,760,2,0,TEXT("PokladDziob")}
    };
    if (ReviewIndex>=int32(UE_ARRAY_COUNT(Views))) { FPlatformMisc::RequestExit(false); return; }
    const Shot& S=Views[ReviewIndex];
    if (ReviewClock==0 && ReviewIndex)
    {
        StartAttempt(false,S.Preset);
        if (S.Preset) Harbor::setWeather(Sim,S.Sea);
        Sim.sea=Sim.seaGoal;
        if (S.Preset) Harbor::setClock(Sim,S.Clock);
        bGunner=ReviewIndex==13;
        bDeckWalk=ReviewIndex>=14;
        if (bDeckWalk) { DeckX=ReviewIndex==14 ? -18.4 : 16.4; DeckY=ReviewIndex==14 ? -1.6 : .5; DeckYaw=ReviewIndex==14 ? .12 : Harbor::Pi+.1; }
        if (ReviewIndex==4) Sim.yaw=2.1;
        ViewIndex=ReviewIndex==6?4:1;
        OrbitTarget=OrbitYaw=S.Angle;
        bClean=ReviewIndex==3 || ReviewIndex==8 || ReviewIndex==9;
    }
    ReviewClock+=Dt;
    if (ReviewClock<(ReviewIndex==0?5.:3.)) return;
    if ((ReviewIndex==10 || ReviewIndex==11) && !bPausedSim)
    {
        bPausedSim=true;
        OpenMenu(ReviewIndex==10 ? MenuPause : MenuSettings);
        ReviewClock-=.4;
        return;
    }
    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Baltic_%s.png"),S.Name),false,false,false);
    ++ReviewIndex;
    ReviewClock=0;
}
