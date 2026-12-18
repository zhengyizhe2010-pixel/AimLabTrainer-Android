#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "TrainingMarker.generated.h"

namespace Loft { struct Scene; }
class UStaticMesh;
class UMaterialInterface;
class UInstancedStaticMeshComponent;

// One component owns a pool of instances grouped by primitive, material and color.
// Used independently for the static room, the moving markers and the first-person model.
UCLASS()
class AIMLABUE_API UTrainingMarker : public USceneComponent
{
    GENERATED_BODY()
public:
    UTrainingMarker();
    void Submit(const Loft::Scene& Scene);
private:
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY() TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY() TMap<uint32, TObjectPtr<UInstancedStaticMeshComponent>> Pools;
    TMap<uint32,TArray<FTransform>> Frames;
    UInstancedStaticMeshComponent* PoolFor(uint32 Key);
};
