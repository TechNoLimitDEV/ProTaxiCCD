#include "PresnyaMode.h"
#include "Evolution.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, DPSCore, "DPSMoscow");

namespace {
FVector WorldPoint(dps::Point p,double h=0){return FVector(-100*p.z,100*p.x,h*100);}
struct Section {
    TArray<FVector> P,N;
    TArray<int32> I;
    TArray<FVector2D> T;
    void Quad(FVector a,FVector b,FVector c,FVector d){
        int32 i=P.Num();
        FVector n=FVector::CrossProduct(c-a,b-a).GetSafeNormal();
        for(FVector v:{a,b,c,d}){P.Add(v);N.Add(n);}
        T.Append({{0,1},{1,1},{1,0},{0,0}});
        I.Append({i,i+1,i+2,i,i+2,i+3,i+2,i+1,i,i+3,i+2,i});
    }
};
}
APresnyaMode::APresnyaMode(){
    DefaultPawnClass=APatrolUnit::StaticClass();
    HUDClass=APresnyaHUD::StaticClass();
}
APatrolUnit::APatrolUnit(){
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    View=CreateDefaultSubobject<UCameraComponent>(TEXT("ThirdPerson"));
    View->SetupAttachment(RootComponent);
    Geometry=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Presnya"));
    Geometry->SetupAttachment(RootComponent);
    Beacon=CreateDefaultSubobject<UPointLightComponent>(TEXT("Strobe"));
    Beacon->SetupAttachment(RootComponent);
    Beacon->SetAttenuationRadius(1450);
}
void APatrolUnit::BeginPlay(){
    Super::BeginPlay();
    SetActorLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    FString text;
    if(!FFileHelper::LoadFileToString(text,*(FPaths::ProjectContentDir()/TEXT("World/Presnya.dps"))))return;
    std::istringstream input(TCHAR_TO_UTF8(*text));
    if(!Map.read(input))return;
    auto* material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(!material||!cube)return;
    Shift=MakeUnique<dps::Service>(Map);
    auto tint=[&](FColor color){
        auto* m=UMaterialInstanceDynamic::Create(material,this);
        m->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(color));return m;
    };
    Section sections[9];
    const FColor palette[]={{39,78,100},{219,227,235},{26,51,70},{16,23,36},{255,220,168},{65,74,85},{100,106,108},{45,51,56},{134,153,167}};
    auto convert=[](presnya::Vec v){return WorldPoint({74.35+v.x*.717-v.y*.697,-193.3-v.x*.697-v.y*.717},v.z);};
    presnya::Tower tower;
    for(const auto& f:tower.mesh)sections[f.surface].Quad(convert(f.a),convert(f.b),convert(f.c),convert(f.d));
    for(auto& b:Map.blocks)if(b.edge.front().length()<950){
        for(size_t i=1;i<b.edge.size();++i){
            auto a=b.edge[i-1],e=b.edge[i];
            sections[8].Quad(WorldPoint(a),WorldPoint(e),WorldPoint(e,b.h),WorldPoint(a,b.h));
        }
    }
    for(size_t i=1;i<Map.axis.size();++i){
        auto a=Map.axis[i-1],b=Map.axis[i],d=(b-a).unit(),r=d.right()*12;
        sections[7].Quad(WorldPoint(a-r-d),WorldPoint(b-r+d),WorldPoint(b+r+d),WorldPoint(a+r-d));
    }
    for(int i=0;i<9;i++){
        auto& m=sections[i];if(!m.P.Num())continue;
        Geometry->CreateMeshSection_LinearColor(i,m.P,m.I,m.N,m.T,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false);
        Geometry->SetMaterial(i,tint(palette[i]));
    }
    auto make=[&](FVector scale,FColor color,USceneComponent* parent){
        auto* p=NewObject<UStaticMeshComponent>(this);
        p->SetupAttachment(parent);p->SetStaticMesh(cube);p->SetMaterial(0,tint(color));
        p->SetCollisionEnabled(ECollisionEnabled::NoCollision);p->RegisterComponent();
        p->SetWorldScale3D(scale);return p;
    };
    make({2000,2000,.04},palette[6],RootComponent)->SetWorldLocation({0,0,-6});
    make({3,2,2.4},palette[3],RootComponent)->SetWorldLocation(WorldPoint(Shift->post+dps::Point{0,-3},1.2));
    Inspector=make({.48,.5,1.8},FColor(9,42,98),RootComponent);
    for(int i=0;i<25;i++){
        auto* p=make({4.55,1.84,.77},i?palette[i%6]:FColor::White,RootComponent);
        Vehicles.Add(p);
        make({2.5,1.6,.64},palette[3],p)->SetRelativeLocation({0,0,84});
        if(!i)make({.25,1.3,.14},FColor::Blue,p)->SetRelativeLocation({0,0,140});
    }
    auto* sun=NewObject<UDirectionalLightComponent>(this);
    sun->RegisterComponent();sun->SetWorldRotation({-28.,52.,0.});sun->SetIntensity(6);
}
bool APatrolUnit::Operate(int32 a){return Shift && a>=0 && a<=10 && Shift->act(dps::Action(a));}
int32 APatrolUnit::CurrentPhase()const{return Shift?int32(Shift->phase):-1;}
void APatrolUnit::Tick(float dt){
    Super::Tick(dt);
    auto* pc=Cast<APlayerController>(GetController());if(!pc||!Shift)return;
    auto& s=*Shift;
    const FKey input[]={EKeys::E,EKeys::T,EKeys::G,EKeys::F,EKeys::B,EKeys::N,EKeys::R,EKeys::H,EKeys::One,EKeys::Two,EKeys::Three};
    for(int i=0;i<11;++i)if(pc->WasInputKeyJustPressed(input[i]))Operate(i);
    double gas=pc->IsInputKeyDown(EKeys::W)-pc->IsInputKeyDown(EKeys::S);
    double steer=pc->IsInputKeyDown(EKeys::D)-pc->IsInputKeyDown(EKeys::A);
    s.step(dt,gas,steer,pc->IsInputKeyDown(EKeys::SpaceBar),s.forward()*gas+s.forward().right()*steer);
    Inspector->SetVisibility(!s.driving);Inspector->SetWorldLocation(WorldPoint(s.person,.9));
    Vehicles[0]->SetWorldLocationAndRotation(WorldPoint(s.car,.66),WorldPoint(s.forward()).Rotation());
    for(int i=0;i<24;i++){
        auto& v=s.cars[i];
        Vehicles[i+1]->SetWorldLocationAndRotation(WorldPoint(s.pos(v),.64),WorldPoint((Map.at(v.s+1)-Map.at(v.s))*v.direction).Rotation());
    }
    Beacon->SetWorldLocation(WorldPoint(s.car,1.9));
    Beacon->SetLightColor(int(s.clock*7)%2?FLinearColor::Blue:FLinearColor::Red);
    Beacon->SetIntensity(s.beacon?32000.f:0.f);
    auto eye=WorldPoint(s.actor()-s.forward()*(s.driving?7.4:5.),3.15);
    View->SetWorldLocationAndRotation(eye,(WorldPoint(s.actor(),1.15)-eye).Rotation());
}
void APresnyaHUD::DrawHUD(){
    Super::DrawHUD();
    auto* p=Cast<APatrolUnit>(GetOwningPawn());
    if(!p||!p->Shift){DrawText(TEXT("Presnya.dps or engine meshes unavailable"),FColor::Red,30,30);return;}
    auto& s=*p->Shift;
    const TCHAR* task[]={TEXT("E  Начать смену"),TEXT("T  Багажник / G  Комплект / T  Закрыть"),TEXT("F  Машина / 35 м / R  Рация / B  Маяки / H  Остановка"),TEXT("Дождитесь остановки"),TEXT("F  Выйти / E  Представиться"),TEXT("E  Причина"),TEXT("E  Документы"),TEXT("E  Планшет"),TEXT("E  Тест"),TEXT("1  Отпустить / 2  Оформить / 3  Медики"),TEXT("Вернитесь к посту / E  Отчёт")};
    DrawRect(FLinearColor(0,0,.03f,.77f),22,20,670,111);
    DrawText(task[p->CurrentPhase()],FColor::White,40,34,nullptr,1.25);
    DrawText(FString::Printf(TEXT("%.0f км/ч     %.0f м"),FMath::Abs(s.speed)*3.6,(s.dest()-s.actor()).length()),FColor::Cyan,40,65);
    if(s.target>=0&&s.phase==dps::Phase::Decision){
        auto& v=s.cars[s.target];
        DrawText(v.needsReferral()?TEXT("Нужны медики"):v.expired()?TEXT("Срок ВУ истёк"):TEXT("Всё в порядке"),FColor::Yellow,40,92);
    }
    DrawText(TEXT("© OpenStreetMap contributors | openstreetmap.org/copyright"),FColor::White,25,Canvas->SizeY-32);
}
