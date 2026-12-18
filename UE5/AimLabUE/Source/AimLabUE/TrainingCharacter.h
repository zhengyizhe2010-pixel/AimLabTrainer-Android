#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TrainingCharacter.generated.h"

UCLASS()
class AIMLABUE_API ATrainingCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ATrainingCharacter();
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    class UCameraComponent* FirstPersonCamera;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void TurnAtRate(float Value);
    void LookUpAtRate(float Value);
    void HandleTouch(ETouchIndex::Type FingerIndex, FVector Location);
};
