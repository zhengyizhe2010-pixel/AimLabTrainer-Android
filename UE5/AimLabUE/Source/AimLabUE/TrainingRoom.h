#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingRoom.generated.h"

class UTrainingMarker;
namespace Loft { struct Course; struct Scene; }
UCLASS()
class AIMLABUE_API ATrainingRoom : public AActor
{
    GENERATED_BODY()
public:
    ATrainingRoom();
    virtual void BeginPlay() override;
    void Present(const Loft::Course& Game);
private:
    UPROPERTY() TObjectPtr<UTrainingMarker> Architecture;
    UPROPERTY() TObjectPtr<UTrainingMarker> Targets;
    UPROPERTY() TObjectPtr<UTrainingMarker> FirstPerson;
    TSharedPtr<Loft::Scene> Geometry;
};
