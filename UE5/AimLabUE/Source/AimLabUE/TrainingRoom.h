#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingRoom.generated.h"

class UTrainingMarker;
class UPointLightComponent;
namespace Loft { struct Course; struct Scene; }
UCLASS()
class AIMLABUE_API ATrainingRoom : public AActor
{
    GENERATED_BODY()
public:
    ATrainingRoom();
    virtual void BeginPlay() override;
    void Present(Loft::Course& Game);
private:
    UPROPERTY() TObjectPtr<UPointLightComponent> MuzzleLight;
    UPROPERTY() TObjectPtr<UTrainingMarker> Architecture;
    UPROPERTY() TObjectPtr<UTrainingMarker> Targets;
    UPROPERTY() TObjectPtr<UTrainingMarker> FirstPerson;
    int32 CurrentSite=0;
    TSharedPtr<Loft::Scene> StaticParts;
    TSharedPtr<Loft::Scene> Geometry;
};
