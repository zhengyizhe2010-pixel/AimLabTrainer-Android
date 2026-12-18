#include "TrainingRoom.h"
#include "TrainingMarker.h"
#include "RangeScene.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"

ATrainingRoom::ATrainingRoom()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("HallRoot"));
    Architecture=CreateDefaultSubobject<UTrainingMarker>(TEXT("TimberHall"));
    Targets=CreateDefaultSubobject<UTrainingMarker>(TEXT("ReactiveMarkers"));
    FirstPerson=CreateDefaultSubobject<UTrainingMarker>(TEXT("ViewModel"));
    Architecture->SetupAttachment(RootComponent);
    Targets->SetupAttachment(RootComponent);
    FirstPerson->SetupAttachment(RootComponent);
    auto* Daylight=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Daylight"));
    Daylight->SetupAttachment(RootComponent);
    Daylight->SetMobility(EComponentMobility::Movable);
    Daylight->SetRelativeRotation(FRotator(-53,32,0));
    Daylight->SetIntensity(4.3f);
    Daylight->SetLightColor(FLinearColor(1,.91f,.78f));
    Daylight->SetCastShadows(false);
    for (int32 I=0;I<3;I++)
    {
        const FName LampName(*FString::Printf(TEXT("Practical_%d"),I));
        auto* Lamp=CreateDefaultSubobject<UPointLightComponent>(LampName);
        Lamp->SetupAttachment(RootComponent);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(FVector(-230+I*665,I==1 ? -190:170,423));
        Lamp->SetAttenuationRadius(1570.f);
        Lamp->SetIntensity(1600.f);
        Lamp->SetLightColor(I==1?FLinearColor(.78f,.93f,1):FLinearColor(1,.84f,.68f));
        Lamp->SetCastShadows(false);
    }
}

void ATrainingRoom::BeginPlay()
{
    Super::BeginPlay();
    Geometry=MakeShared<Loft::Scene>();
    Geometry->hall();
    Architecture->Submit(*Geometry);
}

void ATrainingRoom::Present(const Loft::Course& Game)
{
    if (!Geometry.IsValid()) return;
    Geometry->targets(Game);
    Targets->Submit(*Geometry);
    Geometry->handheld(Game);
    FirstPerson->Submit(*Geometry);
}
