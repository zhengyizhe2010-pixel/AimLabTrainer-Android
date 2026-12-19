#include "TrainingCharacter.h"
#include "TrainingRoom.h"
#include "RangeUI.h"
#include "Misc/Base64.h"
#include "RangeSounds.inl"
#include "RangeBonus.inl"
#include "RangeLoad.inl"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CoreDelegates.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    const FString ProfileSlot(TEXT("LoftProfileV2"));
    void SetOption(const TCHAR* Name, float Value)
    {
        if (IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(Name))
            Var->Set(Value,ECVF_SetByGameSetting);
    }
}
ATrainingCharacter::ATrainingCharacter()
{
    PrimaryActorTick.bCanEverTick=true;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    RootComponent=Camera;
    Camera->bUsePawnControlRotation=false;
    Camera->bConstrainAspectRatio=false;
    Camera->bOverrideAspectRatioAxisConstraint=true;
    Camera->AspectRatioAxisConstraint=EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV;
    SpawnCollisionHandlingMethod=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
}

void ATrainingCharacter::BeginPlay()
{
    Super::BeginPlay();
    Game=MakeShared<Loft::UI>();
    TArray<uint8> Data;
    if (UGameplayStatics::LoadDataFromSlot(Data,ProfileSlot,0))
        Game->restore(Data.GetData(),static_cast<size_t>(Data.Num()));
    Room=GetWorld()->SpawnActor<ATrainingRoom>(ATrainingRoom::StaticClass(),FVector::ZeroVector,FRotator::ZeroRotator);
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this,&ATrainingCharacter::Suspend);
    FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&ATrainingCharacter::Suspend);
    ApplySettings();
}

void ATrainingCharacter::Suspend()
{
    if (Game.IsValid()) { Game->background(); WriteProfile(); }
}

void ATrainingCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    WriteProfile();
    if (Reason==EEndPlayReason::Destroyed && IsValid(Room)) Room->Destroy();
    Super::EndPlay(Reason);
}

void ATrainingCharacter::WriteProfile()
{
    if (!Game.IsValid() || !Game->dirty) return;
    TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(&Game->cfg),sizeof(Loft::Profile));
    if (UGameplayStatics::SaveDataToSlot(Bytes,ProfileSlot,0)) Game->dirty=false;
}

void ATrainingCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindTouch(IE_Pressed,this,&ATrainingCharacter::TouchBegin);
    Input->BindTouch(IE_Repeat,this,&ATrainingCharacter::TouchUpdate);
    Input->BindTouch(IE_Released,this,&ATrainingCharacter::TouchEnd);
    Input->BindKey(EKeys::Escape,IE_Pressed,this,&ATrainingCharacter::Back);
    Input->BindKey(EKeys::Android_Back,IE_Pressed,this,&ATrainingCharacter::Back);
}

void ATrainingCharacter::TouchBegin(ETouchIndex::Type Finger,FVector Point)
{
    if (Game.IsValid()) Game->touch(static_cast<int32>(Finger),0,Point.X,Point.Y);
}
void ATrainingCharacter::TouchUpdate(ETouchIndex::Type Finger,FVector Point)
{
    if (Game.IsValid()) Game->touch(static_cast<int32>(Finger),1,Point.X,Point.Y);
}
void ATrainingCharacter::TouchEnd(ETouchIndex::Type Finger,FVector Point)
{
    if (Game.IsValid()) Game->touch(static_cast<int32>(Finger),2,Point.X,Point.Y);
}
void ATrainingCharacter::Back()
{
    if (Game.IsValid()) Game->back();
}

void ATrainingCharacter::ApplySettings()
{
    const Loft::Profile& Settings=Game->cfg;
    if (LastRate!=Settings.rate && GEngine)
    {
        GEngine->SetMaxFPS(Loft::fpsLimit(Settings.rate));
        LastRate=Settings.rate;
    }
    if (LastQuality!=Settings.quality)
    {
        LastQuality=Settings.quality;
        constexpr float Scales[]={62,80,100};
        SetOption(TEXT("r.ScreenPercentage"),Scales[LastQuality]);
        SetOption(TEXT("sg.AntiAliasingQuality"),float(LastQuality));
        SetOption(TEXT("sg.EffectsQuality"),float(LastQuality));
        SetOption(TEXT("sg.PostProcessQuality"),float(LastQuality));
        SetOption(TEXT("r.MobileContentScaleFactor"),LastQuality==2?0.f:LastQuality==1?1.25f:1.f);
    }
}

void ATrainingCharacter::PlayCues(int32 Flags)
{
    constexpr int32 SampleRate=24000;
    constexpr float Starts[]={420,880,1318,233,622,659};
    constexpr float Ends[]={77,1175,1760,699,777,988};
    constexpr float Times[]={.086f,.105f,.19f,.36f,.069f,.40f};
    for (int32 I=0;I<6;I++)
    {
        if (!(Flags & (1<<I))) continue;
        USoundWaveProcedural* Wave=NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(SampleRate);
        Wave->NumChannels=1;
        Wave->Duration=Times[I];
        Wave->bLooping=false;
        if (I==0 || I==3)
        {
            TArray<uint8> Recording;
            const FString BankEntry(ANSI_TO_TCHAR((I==3 ? CourtyardLoad[0] : Game->cfg.gear<3 ? CourtyardShots[Game->cfg.gear] : BayCues[(Game->cfg.gear-3)%2])));
            if (FBase64::Decode(BankEntry, Recording) && Recording.Num()>0)
            {
                const float Seconds=float(Recording.Num())/(2*SampleRate);
                Wave->Duration=Seconds;
                Wave->QueueAudio(Recording.GetData(),Recording.Num());
                if (UAudioComponent* FX=UGameplayStatics::SpawnSound2D(this,Wave,.75f,FMath::FRandRange(.975f,1.025f)))
                    FX->FadeOut(Seconds+.05f,0.f);
            }
            continue;
        }
        TArray<int16> Samples;
        Samples.SetNumUninitialized(FMath::RoundToInt(Times[I]*SampleRate));
        for (int32 J=0;J<Samples.Num();J++)
        {
            const float T=float(J)/SampleRate;
            const float Fade=FMath::Min(1.f,T*500)*FMath::Square(1-T/Times[I]);
            const float Phase=Loft::Tau*(Starts[I]*T+(Ends[I]-Starts[I])*T*T/(2*Times[I]));
            Samples[J]=static_cast<int16>(Fade*9700*(FMath::Sin(Phase)+.23f*FMath::Sin(2*Phase)+.17f*FMath::Sin(1.5f*Phase)));
        }
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
        if (UAudioComponent* Cue=UGameplayStatics::SpawnSound2D(this,Wave,.72f))
            Cue->FadeOut(Times[I]+.04f,0.f);
    }
}

void ATrainingCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Game.IsValid()) return;
    int32 W=0,H=0;
    if (auto* PC=Cast<APlayerController>(GetController())) PC->GetViewportSize(W,H);
    if (W<1 || H<1) return;
    Game->resize(W,H);
    Game->frame(DeltaSeconds);
    const Loft::V Eye=Game->eye();
    const Loft::V Direction=Game->view().f;
    SetActorLocationAndRotation(FVector(Eye.x,Eye.y,Eye.z),
        FVector(Direction.x,Direction.y,Direction.z).Rotation());
    Camera->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(Game->tanHalfVertical()*float(W)/float(H))));
    if (IsValid(Room)) Room->Present(*Game);
    ApplySettings();
    if (Game->sounds){ PlayCues(Game->sounds); Game->sounds=0; }
    WriteProfile();
}
