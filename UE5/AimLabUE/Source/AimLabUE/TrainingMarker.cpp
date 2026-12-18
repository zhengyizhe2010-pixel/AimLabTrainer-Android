#include "TrainingMarker.h"
#include "RangeScene.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr uint32 RoundShape = 1u << 24;
    constexpr uint32 BallShape = 1u << 26;
    constexpr uint32 Bright = 1u << 25;
    FVector InWorld(const Loft::V& V) { return FVector(V.x,V.y,V.z); }
}
UTrainingMarker::UTrainingMarker()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> DiskAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> BallAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Cube=BoxAsset.Object;
    Cylinder=DiskAsset.Object;
    Sphere=BallAsset.Object;
    Surface=MaterialAsset.Object;
    SetMobility(EComponentMobility::Movable);
}

UInstancedStaticMeshComponent* UTrainingMarker::PoolFor(uint32 Key)
{
    if (auto* Existing=Pools.Find(Key)) return Existing->Get();
    auto* Inst=NewObject<UInstancedStaticMeshComponent>(GetOwner());
    Inst->SetupAttachment(this);
    Inst->SetMobility(EComponentMobility::Movable);
    Inst->SetStaticMesh((Key & BallShape) ? Sphere.Get() : ((Key & RoundShape) ? Cylinder.Get() : Cube.Get()));
    Inst->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Inst->SetGenerateOverlapEvents(false);
    Inst->SetCanEverAffectNavigation(false);
    Inst->SetCastShadow(bArchitecture);
    if (Surface)
    {
        UMaterialInstanceDynamic* Tint=UMaterialInstanceDynamic::Create(Surface,Inst);
        const FColor SRGB((Key>>16)&255,(Key>>8)&255,Key&255);
        FLinearColor Value=FLinearColor::FromSRGBColor(SRGB);
        if (Key & Bright) Value*=1.8f;
        Value.A=1;
        Tint->SetVectorParameterValue(TEXT("Color"),Value);
        Inst->SetMaterial(0,Tint);
    }
    Inst->RegisterComponent();
    Pools.Add(Key,Inst);
    return Inst;
}

void UTrainingMarker::Submit(const Loft::Scene& Scene)
{
    for (auto& Pair:Frames) Pair.Value.Reset();
    for (const Loft::Solid& Piece:Scene.solids)
    {
        if ((Piece.tint & 0xff000000u)==Loft::Sky) continue;
        const uint32 Key=(Piece.tint & 0xffffffu)|(Piece.cylinder?RoundShape:0u)|
            (Piece.lit?Bright:0u)|(Piece.oval?BallShape:0u);
        const FQuat Basis=FRotationMatrix::MakeFromXY(InWorld(Piece.basis.f),InWorld(Piece.basis.r)).ToQuat();
        Frames.FindOrAdd(Key).Emplace(Basis,InWorld(Piece.p),InWorld(Piece.size)*.01);
    }
    for (auto& Pair:Frames)
    {
        auto* Inst=PoolFor(Pair.Key);
        const TArray<FTransform>& Transforms=Pair.Value;
        if (Transforms.Num()!=Inst->GetInstanceCount())
        {
            Inst->ClearInstances();
            if (Transforms.Num()) Inst->AddInstances(Transforms,false,true,false);
        }
        else if (Transforms.Num())
        {
            Inst->BatchUpdateInstancesTransforms(0,Transforms,true,true,true);
        }
    }
}
