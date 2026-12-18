#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "TrainingCharacter.generated.h"

class UCameraComponent;
class ATrainingRoom;
namespace Loft { struct UI; }

UCLASS()
class AIMLABUE_API ATrainingCharacter : public APawn
{
    GENERATED_BODY()
public:
    ATrainingCharacter();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    const Loft::UI* State() const {return Game.Get();}
private:
    UPROPERTY(VisibleAnywhere,Category="Training") TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<ATrainingRoom> Room;
    TSharedPtr<Loft::UI> Game;
    int32 LastQuality=-1;
    int32 LastRate=-1;
    void TouchBegin(ETouchIndex::Type Finger,FVector Point);
    void TouchUpdate(ETouchIndex::Type Finger,FVector Point);
    void TouchEnd(ETouchIndex::Type Finger,FVector Point);
    void Back();
    void Suspend();
    void WriteProfile();
    void ApplySettings();
    void PlayCues(int32 Flags);
};
