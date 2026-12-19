#include "TrainingRoom.h"
#include "TrainingMarker.h"
#include "RangeScene.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PointLightComponent.h"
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
    MuzzleLight=CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
    MuzzleLight->SetupAttachment(RootComponent);
    MuzzleLight->SetMobility(EComponentMobility::Movable);
    MuzzleLight->SetAttenuationRadius(170.f);
    MuzzleLight->SetLightColor(FLinearColor(1.f,.41f,.085f));
    MuzzleLight->SetIntensity(0.f);
    MuzzleLight->SetCastShadows(false);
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
    if(CurrentSite!=Game.cfg.site && StaticParts.IsValid()){
        CurrentSite=Game.cfg.site;StaticParts->hall(CurrentSite);
        Architecture->Submit(*StaticParts);
        Game.setWorld(StaticParts->solids);
    }
    if (Game.walls.empty() && StaticParts.IsValid()) Game.setWorld(StaticParts->solids);
    Geometry->targets(Game);
    Targets->Submit(*Geometry);
    Geometry->handheld(Game);
    const float Heat=Game.heat();
    MuzzleLight->SetIntensity(Heat*360.f);
    if(Heat>0.01f){
        const Loft::Pose Pose=Game.pose();
        const Loft::V P=Pose.muzzle+Pose.frame.f*3.f;
        MuzzleLight->SetWorldLocation(FVector(P.x,P.y,P.z));
        Geometry->tube(P,4.f*Heat,13.f*Heat,0xfff1b7u,
            Loft::Scene::normalAxes(Pose.frame.f),true);
        for(int32 I=0;I<5;++I){
            float Angle=Loft::Tau*Game.lastFX().rnd(I+78);
            const Loft::V D=Pose.frame.apply({11.f,7.f*FMath::Sin(Angle),7.f*FMath::Cos(Angle)});
            Geometry->bar(P,P+D*Heat,1.2f,.8f,0xffad45u,true);
        }
    }
    FirstPerson->Submit(*Geometry);
}
