#include "TrainingCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

ATrainingCharacter::ATrainingCharacter()
{
    PrimaryActorTick.bCanEverTick = false;
    GetCapsuleComponent()->InitCapsuleSize(38.0f, 92.0f);

    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
    FirstPersonCamera->bUsePawnControlRotation = true;

    bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = 420.0f;
    GetCharacterMovement()->BrakingDecelerationWalking = 1500.0f;
    GetCharacterMovement()->GroundFriction = 8.0f;
}

void ATrainingCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis("MoveForward", this, &ATrainingCharacter::MoveForward);
    PlayerInputComponent->BindAxis("MoveRight", this, &ATrainingCharacter::MoveRight);
    PlayerInputComponent->BindAxis("Turn", this, &ATrainingCharacter::TurnAtRate);
    PlayerInputComponent->BindAxis("LookUp", this, &ATrainingCharacter::LookUpAtRate);
    PlayerInputComponent->BindTouch(IE_Pressed, this, &ATrainingCharacter::HandleTouch);
}

void ATrainingCharacter::MoveForward(float Value)
{
    if (Controller && FMath::Abs(Value) > KINDA_SMALL_NUMBER)
        AddMovementInput(GetActorForwardVector(), Value);
}

void ATrainingCharacter::MoveRight(float Value)
{
    if (Controller && FMath::Abs(Value) > KINDA_SMALL_NUMBER)
        AddMovementInput(GetActorRightVector(), Value);
}

void ATrainingCharacter::TurnAtRate(float Value)
{
    AddControllerYawInput(Value);
}

void ATrainingCharacter::LookUpAtRate(float Value)
{
    AddControllerPitchInput(Value);
}

void ATrainingCharacter::HandleTouch(ETouchIndex::Type FingerIndex, FVector Location)
{
    APlayerController* PC = Cast<APlayerController>(Controller);
    if (!PC) return;

    FHitResult Hit;
    const FVector2D ScreenPosition(Location.X, Location.Y);
    if (PC->GetHitResultAtScreenPosition(ScreenPosition, ECC_Visibility, false, Hit))
    {
        AActor* HitActor = Hit.GetActor();
        if (HitActor && HitActor->ActorHasTag(TEXT("TrainingMarker")))
        {
            HitActor->Destroy();
        }
    }
}
