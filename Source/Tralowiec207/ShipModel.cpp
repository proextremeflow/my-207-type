#include "HarborGame.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// High-detail vessel from Tools/build_ship_hd.py. Nanite meshes with named slots; the finish of
// every slot is chosen here. The mesh origin is amidships on the design waterline, as before.
namespace
{
struct FCoat { const TCHAR* Slot; FColor Tint; float Rough,Metal,Glow; float Type; };
// Type: 0 plain, 1 painted plate with weathering, 2 window, 7 anti-slip deck, 8 metal, 9 rubber and cloth.
const FCoat Coats[]={
    {TEXT("hull"),FColor(132,145,150),.46f,.08f,0,1},{TEXT("grey"),FColor(146,158,162),.47f,.08f,0,1},
    {TEXT("deck"),FColor(52,62,67),.84f,.02f,0,7},{TEXT("boot"),FColor(186,176,150),.55f,0,0,1},{TEXT("bottom"),FColor(112,42,36),.8f,0,0,1},
    {TEXT("light"),FColor(184,194,196),.44f,.06f,0,0},{TEXT("panel"),FColor(84,100,108),.5f,.12f,0,0},{TEXT("dark"),FColor(43,52,58),.52f,.25f,0,0},
    {TEXT("rubber"),FColor(22,26,29),.86f,0,0,9},{TEXT("brass"),FColor(181,140,74),.3f,.9f,0,8},{TEXT("glass"),FColor(8,12,14),.04f,0,0,2},
    {TEXT("black"),FColor(17,21,24),.5f,.1f,0,0},{TEXT("white"),FColor(226,228,222),.42f,0,0,0},{TEXT("red"),FColor(176,32,34),.4f,.03f,0,0},
    {TEXT("orange"),FColor(232,92,20),.62f,0,0,9},{TEXT("green"),FColor(34,140,62),.6f,.02f,0,0},{TEXT("rail"),FColor(158,168,171),.42f,.22f,0,0},
    {TEXT("yellow"),FColor(226,190,52),.42f,.02f,0,0},{TEXT("blue"),FColor(26,74,168),.4f,.02f,0,0},{TEXT("canvas"),FColor(110,96,74),.93f,0,0,9},
    {TEXT("hood"),FColor(112,130,138),.07f,0,0,0},{TEXT("rope"),FColor(178,158,124),.95f,0,0,9},{TEXT("rust"),FColor(120,62,44),.9f,.1f,0,0},
    {TEXT("hawser"),FColor(214,142,108),.95f,0,0,9},
    {TEXT("lamp"),FColor(255,226,186),.4f,0,5,8},{TEXT("lens"),FColor(188,204,212),.1f,.55f,.1f,8},
    {TEXT("navred"),FColor(255,30,18),.2f,0,14,8},{TEXT("navgreen"),FColor(30,255,120),.2f,0,14,8},
    {TEXT("floor"),FColor(58,66,66),.72f,0,0,9},{TEXT("ceiling"),FColor(176,181,172),.8f,0,0,0},{TEXT("wall"),FColor(146,160,146),.62f,0,0,0},
    {TEXT("door"),FColor(116,132,120),.5f,.05f,0,0},{TEXT("console"),FColor(74,86,88),.5f,.1f,0,9},{TEXT("key"),FColor(148,164,168),.5f,0,.25f,0},
    {TEXT("keydark"),FColor(20,24,27),.6f,0,0,0},{TEXT("gauge"),FColor(14,34,40),.16f,0,.8f,0},{TEXT("seat"),FColor(30,35,40),.7f,0,0,9},
    {TEXT("wood"),FColor(126,80,46),.42f,0,0,0},{TEXT("paper"),FColor(226,219,200),.9f,0,0,0}};
}

UMaterialInterface* AHarborController::ShipCoat(FName Slot)
{
    if (const auto* Hit=ShipCoats.Find(Slot)) return Hit->Get();
    // Surfaces of the bridge room carry photographs: slot, texture, metres per repeat, tone, relief.
    struct FPrint { const TCHAR* Slot; const TCHAR* Map; float Size,Tone,Relief; };
    const FPrint Prints[]={{TEXT("floor"),TEXT("Floor"),1.2f,.9f,1.f},{TEXT("wall"),TEXT("Metal"),2.1f,.28f,.8f},{TEXT("ceiling"),TEXT("Metal"),2.4f,.22f,.7f},
        {TEXT("door"),TEXT("Metal"),1.5f,.4f,1.f},{TEXT("console"),TEXT("Metal"),1.3f,.7f,.8f},{TEXT("seat"),TEXT("Leather"),.35f,.8f,1.3f},
        {TEXT("wood"),TEXT("Wood"),.9f,1.2f,1.f},{TEXT("paper"),TEXT("Wood"),1.f,0.f,0.f}};
    const FPrint* Print=nullptr;
    for (const FPrint& P : Prints) if (Slot==P.Slot) Print=&P;
    UMaterialInterface* Parent=LoadObject<UMaterialInterface>(nullptr,Print ? TEXT("/Game/Baltic/M_Room") : TEXT("/Game/Baltic/M_Ship"));
    UMaterialInstanceDynamic* M=UMaterialInstanceDynamic::Create(Parent,this);
    FCoat Coat{TEXT(""),FColor(150,150,150),.5f,0,0,0};
    bool bKnown=false;
    for (const FCoat& C : Coats) if (Slot==C.Slot) { Coat=C; bKnown=true; }
    if (!bKnown) UE_LOG(LogTemp,Warning,TEXT("Ship slot without a finish: %s"),*Slot.ToString());
    M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Coat.Tint));
    M->SetVectorParameterValue(TEXT("Finish"),FLinearColor(Coat.Rough,Coat.Metal,Coat.Glow));
    M->SetScalarParameterValue(TEXT("TypeID"),Coat.Type);
    if (Print)
    {
        M->SetTextureParameterValue(TEXT("Detail"),LoadObject<UTexture>(nullptr,*FString::Printf(TEXT("/Game/Baltic/Tex/T_Room%s"),Print->Map)));
        M->SetVectorParameterValue(TEXT("Print"),FLinearColor(Print->Size,Print->Tone,Print->Relief));
        M->SetScalarParameterValue(TEXT("IsChart"),Slot==TEXT("paper") ? 1.f : 0.f);
    }
    ShipCoats.Add(Slot,M);
    return M;
}

UStaticMeshComponent* AHarborController::ShipPart(const TCHAR* Name,FVector At,USceneComponent* Parent)
{
    UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Baltic/Mesh/%s"),Name));
    if (!Mesh) { UE_LOG(LogTemp,Error,TEXT("Missing ship mesh %s"),Name); return nullptr; }
    auto* Part=NewObject<UStaticMeshComponent>(Vessel.Get());
    Part->SetupAttachment(Parent ? Parent : Vessel->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetStaticMesh(Mesh);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetRelativeLocation(At*100);
    const TArray<FStaticMaterial>& Slots=Mesh->GetStaticMaterials();
    for (int32 I=0;I<Slots.Num();++I) Part->SetMaterial(I,ShipCoat(Slots[I].MaterialSlotName));
    Part->RegisterComponent();
    return Part;
}

bool AHarborController::BuildVessel()
{
    // Unreal Y is starboard, the modelling Y was port.
    HullMesh=ShipPart(TEXT("SM_Hull"),FVector::ZeroVector);
    HouseMesh=ShipPart(TEXT("SM_House"),FVector::ZeroVector);
    Mount=ShipPart(TEXT("SM_Turret"),FVector(11.52,0,0));
    RadarBar=ShipPart(TEXT("SM_Radar"),FVector(1.75,0,11.05));
    CabinMesh=ShipPart(TEXT("SM_Bridge"),FVector::ZeroVector);
    if (!HullMesh || !HouseMesh || !Mount || !RadarBar || !CabinMesh) return false;
    Wheel=ShipPart(TEXT("SM_Wheel"),FVector(7.05,0,5.02));
    LeverPort=ShipPart(TEXT("SM_Lever"),FVector(7.42,.62,5.07));
    LeverStbd=ShipPart(TEXT("SM_Lever"),FVector(7.42,.82,5.07));
    if (LeverStbd) LeverStbd->SetMaterial(0,ShipCoat(TEXT("rail")));
    if (LeverStbd) LeverStbd->SetMaterial(1,ShipCoat(TEXT("green")));
    Flag=ShipPart(TEXT("SM_Flag"),FVector(-18.74,-.62,3.82));
    if (Flag)
    {
        FlagMat=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_Flag")),this);
        Flag->SetMaterial(0,FlagMat);
        Flag->SetBoundsScale(2);
    }
    CabinParts={CabinMesh,Wheel,LeverPort,LeverStbd};
    for (int32 I=0;I<4;++I)
    {
        auto* Panel=ShipPart(*FString::Printf(TEXT("SM_Screen%d"),I),FVector::ZeroVector);
        if (!Panel) return false;
        auto* Page=UKismetRenderingLibrary::CreateRenderTarget2D(this,1024,512,RTF_RGBA8,FLinearColor::Black,true);
        auto* M=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_Screen")),this);
        M->SetTextureParameterValue(TEXT("Page"),Page);
        Panel->SetMaterial(0,M);
        Panel->SetCastShadow(false);
        CabinParts.Add(Panel);
        ScreenPages.Add(Page);
        ScreenMats.Add(M);
    }
    for (double X : {5.0,6.6})
    {
        auto* Lamp=NewObject<UPointLightComponent>(Vessel.Get());
        Lamp->SetupAttachment(Vessel->GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->IntensityUnits=ELightUnits::Candelas;
        Lamp->SetRelativeLocation(FVector(X,0,6.2)*100);
        Lamp->SetAttenuationRadius(520);
        Lamp->SetSourceRadius(12);
        Lamp->SetSpecularScale(.2f);       // no glare on the displays
        Lamp->SetCastShadows(X>6);
        Lamp->SetIntensity(0);
        Lamp->RegisterComponent();
        CabinLamps.Add(Lamp);
    }
    for (auto& Part : CabinParts) if (Part) Part->SetVisibility(false);
    return true;
}

void AHarborController::PresentShip()
{
    if (!HullMesh) return;
    const bool bRoom=InBridge() && !bPhoto;
    const bool bSeen=Sim.voyage || !bMenu || !Sim.voyage;
    HullMesh->SetVisibility(bSeen);
    HouseMesh->SetVisibility(!bRoom);
    RadarBar->SetVisibility(!bRoom);
    for (auto& Part : CabinParts) if (Part) Part->SetVisibility(bRoom);
    const double Now=bMenu ? GetWorld()->GetTimeSeconds() : Sim.time;
    const bool bSpin=!Sim.voyage || Harbor::deviceOn(BridgeState,2);
    if (bSpin) RadarBar->SetRelativeRotation(FRotator(0,FMath::Fmod(Now*144.,360.),0));   // 24 rpm
    // The ensign streams with the wind felt on board.
    if (Flag && FlagMat)
    {
        const double WX=Sim.voyage ? Harbor::windX(Sim)-Harbor::speedX(Sim,0,0) : -1.4-Sim.u;
        const double WY=Sim.voyage ? Harbor::windY(Sim)-Harbor::speedY(Sim,0,0) : 2.3;
        const double Force=FMath::Sqrt(WX*WX+WY*WY);
        // The cloth is modelled along -X, so the staff edge points into the wind.
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(-WY,-WX));
        FlagYaw=FMath::FixedTurn(FlagYaw,Yaw,90.*GetWorld()->GetDeltaSeconds());
        Flag->SetWorldRotation(FRotator(0,FlagYaw,0));
        FlagMat->SetScalarParameterValue(TEXT("Wind"),float(FMath::Clamp(Force/14.,.08,1.)));
    }
    const double Alt=bMenu ? .115 : Harbor::sunElevation(Sim.clock,Sim.day);
    const float Day=FMath::SmoothStep(-.16f,.12f,float(Alt));
    const float Wet=Sim.voyage ? float(Harbor::rainOf(Sim)) : 0.f;
    ShipWet=FMath::FInterpTo(ShipWet,FMath::Max(Wet,Sim.voyage ? float(.7*Harbor::sprayOf(Sim)) : 0.f),GetWorld()->GetDeltaSeconds(),.35f);
    const bool bDim=BridgeState.night>0;
    for (const auto& Pair : ShipCoats)
    {
        Pair.Value->SetVectorParameterValue(TEXT("Weather"),FLinearColor(Day,0,0));
        Pair.Value->SetScalarParameterValue(TEXT("Wet"),bRoom && !HullMesh ? 0.f : ShipWet);
        Pair.Value->SetScalarParameterValue(TEXT("Inside"),FMath::Square(1.f-Day)*.85f);
    }
    const FLinearColor LampTint=bDim ? FLinearColor(1,.10f,.04f) : FLinearColor(1,.83f,.64f);
    for (auto& Lamp : CabinLamps)
    {
        Lamp->SetVisibility(bRoom);
        Lamp->SetLightColor(LampTint);
        Lamp->SetIntensity(bDim ? .25f : FMath::Lerp(.8f,5.f,Day));
    }
    if (!bRoom) return;
    auto Lever=[](UStaticMeshComponent* C,double Value) { if (C) C->SetRelativeRotation(FRotator(-Value*40,0,0)); };
    Lever(LeverPort,BridgeState.leverPort);
    Lever(LeverStbd,BridgeState.leverStbd);
    if (Wheel) Wheel->SetRelativeRotation(FRotator(0,0,BridgeState.wheel));
    for (auto& M : ScreenMats) M->SetScalarParameterValue(TEXT("Level"),float(BridgeState.brightness)*FMath::Lerp(.45f,1.5f,Day));
    if (GetWorld()->GetTimeSeconds()<NextScreens) return;
    NextScreens=GetWorld()->GetTimeSeconds()+1./15;
    PaintScreens();
}
