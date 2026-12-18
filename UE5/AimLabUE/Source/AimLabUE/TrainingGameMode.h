#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TrainingGameMode.generated.h"

UCLASS()
class AIMLABUE_API ATrainingGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ATrainingGameMode();
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};
