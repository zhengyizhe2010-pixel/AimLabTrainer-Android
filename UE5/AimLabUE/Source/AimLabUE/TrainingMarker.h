#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingMarker.generated.h"

UCLASS()
class AIMLABUE_API ATrainingMarker : public AActor
{
    GENERATED_BODY()

public:
    ATrainingMarker();
    virtual void Tick(float DeltaSeconds) override;

protected:
    UPROPERTY(VisibleAnywhere)
    class UStaticMeshComponent* MarkerMesh;
};
