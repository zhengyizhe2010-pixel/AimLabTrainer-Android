#include "TrainingGameMode.h"
#include "TrainingCharacter.h"
#include "TrainingMarker.h"
#include "TrainingRoom.h"
#include "Engine/World.h"

ATrainingGameMode::ATrainingGameMode()
{
    DefaultPawnClass = ATrainingCharacter::StaticClass();
    PlayerControllerClass = APlayerController::StaticClass();
}

void ATrainingGameMode::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World = GetWorld();
    if (!World) return;

    World->SpawnActor<ATrainingRoom>(ATrainingRoom::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

    const FVector MarkerLocations[] = {
        FVector(700, -450, 150), FVector(900, 0, 220),
        FVector(650, 420, 170), FVector(1100, -250, 350),
        FVector(1000, 300, 280)
    };

    for (const FVector& Location : MarkerLocations)
        World->SpawnActor<ATrainingMarker>(ATrainingMarker::StaticClass(), Location, FRotator::ZeroRotator);
}
