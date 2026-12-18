#include "TrainingGameMode.h"
#include "TrainingCharacter.h"
#include "TrainingHUD.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"

ATrainingGameMode::ATrainingGameMode()
{
    DefaultPawnClass=ATrainingCharacter::StaticClass();
    HUDClass=ATrainingHUD::StaticClass();
}

AActor* ATrainingGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    if (AActor* Existing=Super::ChoosePlayerStart_Implementation(Player)) return Existing;
    return GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(),FVector(0,0,164),FRotator::ZeroRotator);
}
