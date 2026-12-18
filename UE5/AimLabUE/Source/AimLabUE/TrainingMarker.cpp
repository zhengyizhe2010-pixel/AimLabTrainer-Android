#include "TrainingMarker.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ATrainingMarker::ATrainingMarker()
{
    PrimaryActorTick.bCanEverTick = true;
    MarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MarkerMesh"));
    RootComponent = MarkerMesh;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (SphereMesh.Succeeded()) MarkerMesh->SetStaticMesh(SphereMesh.Object);
    MarkerMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    MarkerMesh->SetCollisionResponseToAllChannels(ECR_Block);
    MarkerMesh->SetGenerateOverlapEvents(false);
    MarkerMesh->SetRelativeScale3D(FVector(0.45f));
    Tags.Add(TEXT("TrainingMarker"));
}

void ATrainingMarker::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    AddActorLocalRotation(FRotator(0.0f, 35.0f * DeltaSeconds, 0.0f));
}
