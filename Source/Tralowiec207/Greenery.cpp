#include "HarborGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// Trees from Tools/make_trees.py: three broadleaf crowns and two pines, 10 m tall before scaling.
// One instance group per mesh. Season and wind change the shared leaf materials.
void AHarborController::PlantTree(int32 Kind,FVector At,double Height,double Turn)
{
    constexpr int32 Kinds=5;
    if (TreeGroups.IsEmpty())
    {
        auto* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Baltic/M_Leaf"));
        LeafMat=UMaterialInstanceDynamic::Create(Parent,this);
        NeedleMat=UMaterialInstanceDynamic::Create(Parent,this);
        for (int32 I=0;I<Kinds;++I)
        {
            auto* Group=NewObject<UInstancedStaticMeshComponent>(Terrain.Get());
            Group->SetupAttachment(Terrain->GetRootComponent());
            Group->SetMobility(EComponentMobility::Movable);
            Group->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Baltic/Mesh/SM_Tree%d"),I)));
            Group->SetMaterial(0,Paint(I<3 ? FColor(92,82,70) : FColor(122,84,62),0));
            Group->SetMaterial(1,I<3 ? LeafMat : NeedleMat);
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCullDistances(560000,640000);
            Group->WorldPositionOffsetDisableDistance=30000;     // sway is invisible past 300 m
            Group->SetAffectDistanceFieldLighting(false);
            Group->RegisterComponent();
            TreeGroups.Add(Group);
        }
    }
    const double Size=Height/10.;
    // The same place always grows the same tree: the width varies with the position, not at random.
    const double Width=Size*(.88+.24*FMath::Frac(FMath::Abs(At.X*.137+At.Y*.071)));
    TreeGroups[FMath::Clamp(Kind,0,Kinds-1)]->AddInstance(FTransform(FRotator(0,Turn,0),At*100,FVector(Width,Width,Size)),true);
}

void AHarborController::PresentTrees(int32 Season)
{
    if (!LeafMat) return;
    const FLinearColor Leaf[4]={{.95f,1.12f,.62f},{.78f,.90f,.70f},{2.3f,1.05f,.36f},{1.5f,1.f,.7f}};
    const float Bare[4]={.18f,0,.30f,.965f};
    LeafMat->SetVectorParameterValue(TEXT("Color"),Leaf[FMath::Clamp(Season,0,3)]);
    LeafMat->SetScalarParameterValue(TEXT("Bare"),Bare[FMath::Clamp(Season,0,3)]);
    NeedleMat->SetVectorParameterValue(TEXT("Color"),Season==3 ? FLinearColor(1.5f,1.6f,1.75f) : FLinearColor(.85f,.9f,.85f));
}
