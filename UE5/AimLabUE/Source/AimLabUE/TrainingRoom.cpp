#include "TrainingRoom.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ATrainingRoom::ATrainingRoom()
{
    USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!CubeMesh.Succeeded()) return;

    UStaticMesh* Cube = CubeMesh.Object;
    auto AddBox = [this, Cube](const TCHAR* Name, FVector Location, FVector Scale)
    {
        UStaticMeshComponent* Box = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
        Box->SetupAttachment(RootComponent);
        Box->SetStaticMesh(Cube);
        Box->SetRelativeLocation(Location);
        Box->SetRelativeScale3D(Scale);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    };

    AddBox(TEXT("Floor"), FVector(0, 0, -20), FVector(24, 18, 0.4f));
    AddBox(TEXT("BackWall"), FVector(1150, 0, 350), FVector(0.4f, 18, 7));
    AddBox(TEXT("LeftWall"), FVector(0, -850, 350), FVector(24, 0.4f, 7));
    AddBox(TEXT("RightWall"), FVector(0, 850, 350), FVector(24, 0.4f, 7));
    AddBox(TEXT("Ceiling"), FVector(0, 0, 720), FVector(24, 18, 0.4f));
}
