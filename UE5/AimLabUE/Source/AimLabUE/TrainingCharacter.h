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
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    class UCameraComponent* FirstPersonCamera;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mobile Controls")
    float VirtualStickRadius = 110.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mobile Controls")
    float LookSensitivity = 0.12f;

    int32 MoveFinger = INDEX_NONE;
    int32 LookFinger = INDEX_NONE;
    FVector2D MoveOrigin = FVector2D::ZeroVector;
    FVector2D LastLookPosition = FVector2D::ZeroVector;
    FVector2D MoveInput = FVector2D::ZeroVector;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void TurnAtRate(float Value);
    void LookUpAtRate(float Value);
    void OnTouch(ETouchIndex::Type FingerIndex, ETouchType::Type TouchType, FVector Location);
    void UpdateVirtualMovement();
    void TrySelectMarker(const FVector2D& ScreenPosition);
};
