#include "TrainingCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"

ATrainingCharacter::ATrainingCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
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
    GetCharacterMovement()->MaxAcceleration = 1800.0f;
}

void ATrainingCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis("MoveForward", this, &ATrainingCharacter::MoveForward);
    PlayerInputComponent->BindAxis("MoveRight", this, &ATrainingCharacter::MoveRight);
    PlayerInputComponent->BindAxis("Turn", this, &ATrainingCharacter::TurnAtRate);
    PlayerInputComponent->BindAxis("LookUp", this, &ATrainingCharacter::LookUpAtRate);

    PlayerInputComponent->BindTouch(ETouchIndex::Touch1, ETouchType::Began, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch1, ETouchType::Moved, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch1, ETouchType::Ended, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch2, ETouchType::Began, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch2, ETouchType::Moved, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch2, ETouchType::Ended, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch3, ETouchType::Began, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch3, ETouchType::Moved, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch3, ETouchType::Ended, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch4, ETouchType::Began, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch4, ETouchType::Moved, this, &ATrainingCharacter::OnTouch);
    PlayerInputComponent->BindTouch(ETouchIndex::Touch4, ETouchType::Ended, this, &ATrainingCharacter::OnTouch);
}

void ATrainingCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateVirtualMovement();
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

void ATrainingCharacter::OnTouch(ETouchIndex::Type FingerIndex, ETouchType::Type TouchType, FVector Location)
{
    const int32 Finger = static_cast<int32>(FingerIndex);
    const FVector2D Position(Location.X, Location.Y);
    APlayerController* PC = Cast<APlayerController>(Controller);
    if (!PC) return;

    if (TouchType == ETouchType::Began)
    {
        int32 ViewX = 0, ViewY = 0;
        PC->GetViewportSize(ViewX, ViewY);
        if (Position.X < ViewX * 0.5f && MoveFinger == INDEX_NONE)
        {
            MoveFinger = Finger;
            MoveOrigin = Position;
            MoveInput = FVector2D::ZeroVector;
        }
        else if (Position.X >= ViewX * 0.5f && LookFinger == INDEX_NONE)
        {
            LookFinger = Finger;
            LastLookPosition = Position;
            TrySelectMarker(Position);
        }
    }
    else if (TouchType == ETouchType::Moved)
    {
        if (Finger == MoveFinger)
        {
            const FVector2D Delta = (Position - MoveOrigin) / FMath::Max(VirtualStickRadius, 1.0f);
            MoveInput = Delta.GetClampedToMaxSize(1.0f);
        }
        else if (Finger == LookFinger)
        {
            const FVector2D Delta = Position - LastLookPosition;
            AddControllerYawInput(Delta.X * LookSensitivity);
            AddControllerPitchInput(-Delta.Y * LookSensitivity);
            LastLookPosition = Position;
        }
    }
    else if (TouchType == ETouchType::Ended)
    {
        if (Finger == MoveFinger)
        {
            MoveFinger = INDEX_NONE;
            MoveInput = FVector2D::ZeroVector;
        }
        if (Finger == LookFinger)
            LookFinger = INDEX_NONE;
    }
}

void ATrainingCharacter::UpdateVirtualMovement()
{
    if (MoveFinger == INDEX_NONE || !Controller) return;
    AddMovementInput(GetActorForwardVector(), MoveInput.Y);
    AddMovementInput(GetActorRightVector(), MoveInput.X);
}

void ATrainingCharacter::TrySelectMarker(const FVector2D& ScreenPosition)
{
    APlayerController* PC = Cast<APlayerController>(Controller);
    if (!PC) return;

    FHitResult Hit;
    if (PC->GetHitResultAtScreenPosition(ScreenPosition, ECC_Visibility, false, Hit))
    {
        AActor* HitActor = Hit.GetActor();
        if (HitActor && HitActor->ActorHasTag(TEXT("TrainingMarker")))
            HitActor->Destroy();
    }
}
