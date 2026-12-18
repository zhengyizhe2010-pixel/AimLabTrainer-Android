#include "TrainingRoom.h"
#include "TrainingMarker.h"
#include "RangeScene.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"

ATrainingRoom::ATrainingRoom()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("HallRoot"));
    Architecture=CreateDefaultSubobject<UTrainingMarker>(TEXT("Courtyard"));
    Targets=CreateDefaultSubobject<UTrainingMarker>(TEXT("ReactiveMarkers"));
    FirstPerson=CreateDefaultSubobject<UTrainingMarker>(TEXT("ViewModel"));
    Architecture->bArchitecture=true;
    Architecture->SetupAttachment(RootComponent);
    Targets->SetupAttachment(RootComponent);
    FirstPerson->SetupAttachment(RootComponent);
    auto* Daylight=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Daylight"));
    Daylight->SetupAttachment(RootComponent);
    Daylight->SetMobility(EComponentMobility::Movable);
    Daylight->SetRelativeRotation(FRotator(-53,32,0));
    Daylight->SetIntensity(4.3f);
    Daylight->SetLightColor(FLinearColor(1,.91f,.78f));
    Daylight->SetCastShadows(true);
    Daylight->SetAtmosphereSunLight(true);
    auto* Sky=CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("CourtyardAtmosphere"));
    Sky->SetupAttachment(RootComponent);
    auto* Ambient=CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyFill"));
    Ambient->SetupAttachment(RootComponent);
    Ambient->SetMobility(EComponentMobility::Movable);
    Ambient->SetIntensity(1.3f);
}

void ATrainingRoom::BeginPlay()
{
    Super::BeginPlay();
    Geometry=MakeShared<Loft::Scene>();
    StaticParts=MakeShared<Loft::Scene>();
    StaticParts->hall();
    Architecture->Submit(*StaticParts);
}

void ATrainingRoom::Present(Loft::Course& Game)
{
    if (!Geometry.IsValid()) return;
    if (Game.walls.empty() && StaticParts.IsValid()) Game.setWorld(StaticParts->solids);
    Geometry->targets(Game);
    Targets->Submit(*Geometry);
    Geometry->handheld(Game);
    FirstPerson->Submit(*Geometry);
}
