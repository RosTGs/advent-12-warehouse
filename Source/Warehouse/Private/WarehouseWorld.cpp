#include "WarehouseWorld.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
const TCHAR* CubePath=TEXT("/Engine/BasicShapes/Cube.Cube");
UStaticMeshComponent* Part(AActor& Owner,USceneComponent* Parent,FName Name,FVector Location,FVector Dimensions,FLinearColor Tint,bool Solid=false,
                           UMaterialInterface* MaterialParent=nullptr)
{
    auto* Mesh=NewObject<UStaticMeshComponent>(&Owner,Name);
    Owner.AddInstanceComponent(Mesh);
    Mesh->SetupAttachment(Parent);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,CubePath));
    Mesh->SetRelativeLocation(Location);
    Mesh->SetRelativeScale3D(Dimensions/100.0);
    Mesh->SetCollisionEnabled(Solid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    if (MaterialParent) Mesh->SetMaterial(0,MaterialParent);
    Mesh->RegisterComponent();
    if (auto* Material=Mesh->CreateAndSetMaterialInstanceDynamic(0)) Material->SetVectorParameterValue(TEXT("Color"),Tint);
    return Mesh;
}
FString Display(const std::string& Text){return UTF8_TO_TCHAR(Text.c_str());}
void SetSign(UTextRenderComponent* Text,FVector Position,float Size)
{
    Text->SetRelativeLocation(Position);
    Text->SetRelativeRotation(FRotator(0,180,0));
    Text->SetWorldSize(Size);
    Text->SetHorizontalAlignment(EHTA_Center);
    Text->SetVerticalAlignment(EVRTA_TextCenter);
}
}

ALocationBase::ALocationBase()
{
    Socket=CreateDefaultSubobject<USphereComponent>(TEXT("ForkPocket"));
    SetRootComponent(Socket);
    Socket->InitSphereRadius(18);
    Socket->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    Sign=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Address"));
    Sign->SetupAttachment(Socket);
    SetSign(Sign,FVector(-9,0,112),34);
}
void ALocationBase::Mark(const FString& InAddress,const FColor& Color)
{
    Address=InAddress;
    const bool Rack=IsA<AStorageBin>();
    const FLinearColor Ink(.018f,.055f,.076f);
    const FLinearColor Trim=Rack && Address.EndsWith(TEXT("-U")) ? FLinearColor(.025f,.64f,.65f) : FLinearColor(Color);
    Sign->SetText(FText::FromString(IsA<ADispatchBay>()?TEXT("OUT"):Address));
    Sign->SetTextRenderColor(FColor(249,250,226));
    Part(*this,Socket,TEXT("Nameplate"),FVector(-4,0,112),FVector(6,142,43),Ink);
    Part(*this,Socket,TEXT("LimitStrip"),FVector(-5,0,89),FVector(6,142,5),Trim);
    for (int Side:{-1,1})
        Part(*this,Socket,Side<0?TEXT("LeftPost"):TEXT("RightPost"),FVector(0,Side*71,64),
            FVector(8,7,Rack?156:135),FLinearColor(.10f,.21f,.23f),true);
    Part(*this,Socket,TEXT("Shelf"),FVector(45,0,-10),FVector(95,134,8),FLinearColor(Color));
    if (IsA<AStorageBin>()) Part(*this,Socket,TEXT("BackRail"),FVector(100,0,30),FVector(9,134,65),FLinearColor(.12,.16,.19),true);
    Part(*this,Socket,TEXT("RearPost"),FVector(95,65,54),FVector(7,7,130),FLinearColor(Color),true);
}
APalletActor::APalletActor()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Pocket")));
    Tag=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
    Tag->SetupAttachment(RootComponent);
    SetSign(Tag,FVector(-13,0,77),12);
}
void APalletActor::Mark(const FString& Id,const FString& Label,bool IsLamp)
{
    Part(*this,RootComponent,TEXT("LoadTagBack"),FVector(-11,0,77),FVector(2,108,16),FLinearColor(.025,.07,.092));
    Tag->SetText(FText::FromString(Id+TEXT("   ")+Label));
    if (IsLamp)
    {
        const TCHAR* Path=TEXT("/Game/Warehouse/Lamp/SM_LampPallet/StaticMeshes/SM_LampPallet.SM_LampPallet");
        if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path))
        {
            auto* Lamp=NewObject<UStaticMeshComponent>(this,TEXT("LampCase"));
            AddInstanceComponent(Lamp);
            Lamp->SetupAttachment(RootComponent);
            Lamp->SetStaticMesh(Mesh);
            const auto Bounds=Mesh->GetBounds();
            const auto E=Bounds.BoxExtent;
            const double Scale=FMath::Min3(85.0/(2*FMath::Min(E.X,E.Y)),86.0/(2*FMath::Max(E.X,E.Y)),76.0/(2*E.Z));
            Lamp->SetRelativeScale3D(FVector(Scale));
            Lamp->SetRelativeLocation(FVector(38,0,-6+(E.Z-Bounds.Origin.Z)*Scale));
            Lamp->SetRelativeRotation(FRotator(0,E.X>E.Y?90:0,0));
            Lamp->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
            Lamp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Lamp->RegisterComponent();
            return;
        }
    }
    for (int Side:{-1,0,1})
        Part(*this,RootComponent,FName(*FString::Printf(TEXT("Runner%d"),Side)),FVector(39,Side*32,0),FVector(86,12,9),FLinearColor(.55,.28,.08));
    Part(*this,RootComponent,TEXT("Deck"),FVector(39,0,6),FVector(86,82,5),FLinearColor(.76,.49,.19));
    Part(*this,RootComponent,TEXT("Band"),FVector(40,0,38),FVector(12,76,62),FLinearColor(.98,.53,.04));
    Part(*this,RootComponent,TEXT("Ticket"),FVector(0,0,38),FVector(2,68,34),FLinearColor(.015,.08,.10));
    Part(*this,RootComponent,TEXT("Crate"),FVector(40,0,38),FVector(77,73,60),FLinearColor(.04,.36,.39));

}
UForkComponent::UForkComponent()
{
    InitSphereRadius(18);
    SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}
ALocationBase* UForkComponent::ClosestSocket() const
{
    TArray<AActor*> Hits;
    GetOverlappingActors(Hits,ALocationBase::StaticClass());
    ALocationBase* Best=nullptr;
    for (auto* Hit:Hits)
        if (!Best || FVector::DistSquared(GetComponentLocation(),Hit->GetActorLocation())<
                     FVector::DistSquared(GetComponentLocation(),Best->GetActorLocation())) Best=CastChecked<ALocationBase>(Hit);
    return Best;
}
AForkliftPawn::AForkliftPawn()
{
    PrimaryActorTick.bCanEverTick=true;
    auto* Body=CreateDefaultSubobject<UBoxComponent>(TEXT("Chassis"));
    Body->InitBoxExtent(FVector(64,44,40));
    Body->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(Body);
    Hydraulic=CreateDefaultSubobject<UAudioComponent>(TEXT("Hydraulic"));
    Hydraulic->SetupAttachment(Body);Hydraulic->bAutoActivate=false;Hydraulic->SetVolumeMultiplier(.24f);
    Fork=CreateDefaultSubobject<UForkComponent>(TEXT("Forks"));
    Fork->SetupAttachment(Body);
    Fork->SetRelativeLocation(FVector(110,0,-35));
    auto* Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("DriverCamera"));
    Camera->SetupAttachment(Body);
    Camera->SetRelativeLocation(FVector(-216,190,242));
    Camera->SetRelativeRotation(FRotator(-23,-18,0));
}
void AForkliftPawn::BeginPlay()
{
    Super::BeginPlay();
    Hydraulic->SetSound(LoadObject<USoundBase>(nullptr,TEXT("/Game/Warehouse/Audio/Hydraulic.Hydraulic")));
    const TCHAR* const CanopyPath=TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
    UMaterialInterface* const CanopyParent=LoadObject<UMaterialInterface>(nullptr,CanopyPath);
    if (!CanopyParent)
    {
        UE_LOG(LogTemp,Error,TEXT("Canopy requires the cooked material %s"),CanopyPath);
    }
    Part(*this,RootComponent,TEXT("Canopy"),FVector(-4,0,128),FVector(88,97,7),FLinearColor(.95f,.35f,.02f),false,CanopyParent);
    Part(*this,RootComponent,TEXT("Seat"),FVector(-15,0,52),FVector(40,44,18),FLinearColor(.04f,.06f,.07f));
    for (int Side:{-1,1})
    {
        Part(*this,RootComponent,Side<0?TEXT("CabL"):TEXT("CabR"),FVector(-39,Side*42,77),FVector(5,5,102),FLinearColor(.12f,.19f,.26f));
        for (int Front:{-1,1})
        {
            auto* Wheel=Part(*this,RootComponent,FName(*FString::Printf(TEXT("Wheel%d_%d"),Side,Front)),FVector(Front*44,Side*46,-23),FVector(43,43,13),FLinearColor(.025f,.03f,.04f));
            Wheel->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
            Wheel->SetRelativeRotation(FRotator(0,0,90));
        }
    }
    Part(*this,RootComponent,TEXT("Body"),FVector(0,0,3),FVector(122,86,70),FLinearColor(.9,.42,.02));
    for (int Side:{-1,1})
    {
        Part(*this,RootComponent,Side<0?TEXT("MastL"):TEXT("MastR"),FVector(59,Side*33,90),FVector(13,9,240),FLinearColor(.10,.17,.2));
        Tines.Add(Part(*this,Fork,Side<0?TEXT("Left"):TEXT("Right"),FVector(0,Side*22,0),FVector(94,9,5),FLinearColor(.24,.24,.25)));
    }
}
void AForkliftPawn::Stop(){Drive=Turn=Lift=Speed=0; Brake=false; if(Hydraulic) Hydraulic->Stop();}
void AForkliftPawn::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* Mode=GetWorld()->GetAuthGameMode<AWarehouseGameMode>();
    if (!Mode || !Mode->Shift || Mode->Shift->ended()) return;
    const auto& Data=Mode->Data;
    AddActorLocalRotation(FRotator(0,Turn*Data.value("TurnDegS")*Delta,0));
    FVector Before=GetActorLocation();
    AddActorWorldOffset(GetActorForwardVector()*Drive*(Brake?0:Data.value("DriveSpeedCmS"))*Delta,true);
    Speed=Delta>0 ? FVector::Dist(Before,GetActorLocation())/Delta : 0;
    const double BeforeLift=Height;
    Height=FMath::Clamp(Height+Lift*Data.value("LiftSpeedCmS")*Delta,double(Data.value("ForkMinCm")),double(Data.value("ForkMaxCm")));
    Fork->SetRelativeLocation(FVector(110,0,Height-GetActorLocation().Z));
    if (MastDip>0)
    {
        MastDip=FMath::Max(0.0,MastDip-Delta*12.0);
        for (auto* Tine : {Tines[0].Get(),Tines[1].Get()})
        {
            FVector Position=Tine->GetRelativeLocation(); Position.Z=-MastDip;
            Tine->SetRelativeLocation(Position);
        }
    }
    const bool Moving=!FMath::IsNearlyEqual(Height,BeforeLift);
    if (Moving && !Hydraulic->IsPlaying()) Hydraulic->Play();
    if (!Moving && Hydraulic->IsPlaying()) Hydraulic->Stop();
    auto* Near=Fork->ClosestSocket();
    if (Near && FVector::Dist(Fork->GetComponentLocation(),Near->GetActorLocation())>Data.value("ReachCm")) Near=nullptr;
    if (Near && PreviouslyAligned.Get()!=Near) UGameplayStatics::PlaySound2D(this,LoadObject<USoundBase>(nullptr,TEXT("/Game/Warehouse/Audio/Align.Align")),.5f);
    PreviouslyAligned=Near;
}
AWarehouseGameMode::AWarehouseGameMode()
{
    DefaultPawnClass=AForkliftPawn::StaticClass();
    PlayerControllerClass=AWarehouseController::StaticClass();
    PrimaryActorTick.bCanEverTick=true;
}
void AWarehouseGameMode::InitGame(const FString& Map,const FString& Options,FString& Error)
{
    Super::InitGame(Map,Options,Error);
    auto Read=[](const TCHAR* Name){
        FString Csv;
        FFileHelper::LoadFileToString(Csv,*(FPaths::ProjectContentDir()/TEXT("Shift")/Name));
        return std::string(TCHAR_TO_UTF8(*Csv));
    };
    if (Data.load(Read(TEXT("Settings.csv")),Read(TEXT("Sku.csv")),Read(TEXT("Inbound.csv")),Read(TEXT("Orders.csv"))))
    {
        Ledger=NewObject<UWarehouseLedger>(this);
        Ledger->State=MakeUnique<warehouse::Shift>(Data); Shift=Ledger->State.Get();
        OrderBook=NewObject<UOrderBook>(this); OrderBook->Ledger=Ledger;
        Ledger->LocationChanged.AddWeakLambda(this,[this](const FString&,const FString&,const FString&){Refresh();});
    }
    else {Error=TEXT("Проверьте CSV смены в Content/Shift"); return;}
    TArray<UWarehouseCheckpoint*> Candidates;
    bool HadSlot=false;
    for (auto Slot:{TEXT("Advent12_CPP_A"),TEXT("Advent12_CPP_B")})
    {
        if (!UGameplayStatics::DoesSaveGameExist(Slot,0)) continue;
        HadSlot=true;
        if (auto* Save=Cast<UWarehouseCheckpoint>(UGameplayStatics::LoadGameFromSlot(Slot,0))) Candidates.Add(Save);
    }
    Candidates.Sort([](const UWarehouseCheckpoint& A,const UWarehouseCheckpoint& B){return A.Generation>B.Generation;});
    for (auto* S:Candidates)
    {
        if (S->DayId!=12 || S->SchemaVersion!=1 || S->ContentRevision!=1 || S->Generation<=0 ||
            S->TruckLocation.ContainsNaN() || !FMath::IsFinite(S->Yaw) || !FMath::IsFinite(S->ForkHeight) ||
            S->ForkHeight<Data.value("ForkMinCm") || S->ForkHeight>Data.value("ForkMaxCm") ||
            S->ElapsedMs<0 || S->ElapsedMs>Data.value("ShiftSec")*1000) continue;
        warehouse::Shift Candidate(Data);
        if (!Candidate.restore(TCHAR_TO_UTF8(*S->Ledger)) || Candidate.elapsed()!=S->ElapsedMs/1000) continue;
        *Shift=MoveTemp(Candidate);
        Seconds=S->ElapsedMs*.001; StartAt=S->TruckLocation; StartYaw=S->Yaw; StartHeight=S->ForkHeight; Generation=S->Generation;
        Message=S==Candidates[0]?TEXT("Смена восстановлена"):TEXT("Восстановлена предыдущая копия смены");
        return;
    }
    if (HadSlot) Message=TEXT("Начата новая смена после проверки копий");
}
void AWarehouseGameMode::RestartPlayer(AController* Player)
{
    RestartPlayerAtTransform(Player,FTransform(FRotator(0,StartYaw,0),StartAt));
    if (auto* P=Cast<AForkliftPawn>(Player->GetPawn())) {P->Height=StartHeight;P->Fork->SetRelativeLocation(FVector(110,0,StartHeight-StartAt.Z));}
}
void AWarehouseGameMode::StartPlay()
{
    Super::StartPlay();
    if (Shift){BuildFloor(); Refresh();}
}
void AWarehouseGameMode::BuildFloor()
{
    auto* Scene=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Scene);
    Scene->SetRootComponent(Root);
    Root->RegisterComponent();
    Part(*Scene,Root,TEXT("Floor"),FVector(700,300,-17),FVector(5400,4400,30),FLinearColor(.12,.18,.19),true);
    Part(*Scene,Root,TEXT("Terminal"),TerminalPosition+FVector(0,0,65),FVector(55,70,130),FLinearColor(.03,.32,.4),true);
    Part(*Scene,Root,TEXT("TerminalTrim"),TerminalPosition+FVector(0,0,129),FVector(59,74,8),FLinearColor(.97,.42,.028));
    Part(*Scene,Root,TEXT("TerminalScreen"),TerminalPosition+FVector(-29,0,95),FVector(3,55,39),FLinearColor(.018,.055,.076));
    Part(*Scene,Root,TEXT("TerminalKeys"),TerminalPosition+FVector(-33,0,67),FVector(13,55,4),FLinearColor(.97,.42,.028));
    auto* TerminalSign=NewObject<UTextRenderComponent>(Scene);
    TerminalSign->SetupAttachment(Root);
    TerminalSign->RegisterComponent();
    SetSign(TerminalSign,TerminalPosition+FVector(-32,0,95),21);
    TerminalSign->SetText(FText::FromString(TEXT("TAB")));
    auto* Light=GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,1100),FRotator(-55,28,0));
    if (Light)
    {
        Light->SetMobility(EComponentMobility::Movable);
        if (auto* Sun=Light->FindComponentByClass<UDirectionalLightComponent>()) Sun->SetIntensity(3.5f);
    }
    for (int Row=0;Row<Data.value("Rows");++Row)
    {
        const int X=780+Row*(Data.value("AisleCm")+140);
        const FString Letter=FString::Chr(TCHAR('A'+Row));
        Part(*Scene,Root,FName(*(TEXT("Aisle")+Letter)),FVector(X+33,-70,348),FVector(15,119,99),FLinearColor(.018,.10,.15));
        auto* Number=NewObject<UTextRenderComponent>(Scene);
        Number->SetupAttachment(Root); Number->RegisterComponent();
        SetSign(Number,FVector(X+22,-70,348),82);
        Number->SetText(FText::FromString(Letter));
        Number->SetTextRenderColor(FColor(255,196,70));
        for (int I=0;I<Data.value("Sections");++I)
        {
            Part(*Scene,Root,FName(*FString::Printf(TEXT("Guide%d_%d"),Row,I)),FVector(X-119,I*210,1),
                FVector(170,5,1),FLinearColor(.85,.56,.15));
            for (int Side:{-1,1})
                Part(*Scene,Root,FName(*FString::Printf(TEXT("Stop%d_%d_%d"),Row,I,Side)),FVector(X-85,I*210+Side*51,1),
                    FVector(32,6,1),FLinearColor(.75,.85,.86));
        }
    }
    auto Add=[&](UClass* Type,const FString& Name,FVector Position,FColor Color){
        auto* Place=GetWorld()->SpawnActor<ALocationBase>(Type,Position,FRotator::ZeroRotator);
        Place->Mark(Name,Color);
        Locations.Add(Name,Place);
    };
    for (auto& Entry:Shift->bins())
    {
        const auto& Address=Entry.first;
        int Row=Address[0]-'A', Section=FCString::Atoi(*Display(Address.substr(1,2)));
        double H=Data.value(Address.back()=='U'?"UpperShelfCm":"ForkMinCm");
        Add(AStorageBin::StaticClass(),Display(Address),FVector(780+Row*(Data.value("AisleCm")+140),(Section-1)*210,H),FColor::Orange);
    }
    for (int i=1;i<=Data.value("ReceivingSlots");++i)
        Add(AReceivingBay::StaticClass(),FString::Printf(TEXT("R%d"),i),FVector(250,(i-1)*200,Data.value("ForkMinCm")),FColor::Cyan);
    Add(ADispatchBay::StaticClass(),TEXT("Dispatch"),FVector(250,-420,Data.value("ForkMinCm")),FColor::Green);
}
void AWarehouseGameMode::Refresh()
{
    auto* Controller=GetWorld()->GetFirstPlayerController();
    auto* Truck=Controller?Cast<AForkliftPawn>(Controller->GetPawn()):nullptr;
    for (auto& Entry:Shift->inventory())
    {
        auto& P=Entry.second;
        FString Id=Display(P.id);
        auto& Load=Loads.FindOrAdd(Id);
        if (P.location=="Shipped")
        {
            if (Load) {Load->Destroy(); Loads.Remove(Id);}
            continue;
        }
        if (!Load){Load=GetWorld()->SpawnActor<APalletActor>(); Load->Mark(Id,Display(P.label),P.sku=="LAMP");}
        USceneComponent* Anchor=nullptr;
        if (P.location=="Fork"){if (Truck) Anchor=Truck->Fork;}
        else if (auto* Found=Locations.Find(Display(P.location))) Anchor=(*Found)->Socket;
        if (Anchor && Load->GetRootComponent()->GetAttachParent()!=Anchor)
            Load->AttachToComponent(Anchor,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    }
}
void AWarehouseGameMode::Tick(float Delta)
{
    Super::Tick(Delta);
    if (!Shift || Shift->ended()) return;
    Seconds+=Delta;
    if (int(Seconds)!=Shift->elapsed())
    {
        auto Count=Shift->inventory().size();
        Shift->advanceTo(int(Seconds));
        Refresh();
        if (Shift->ended() || Shift->inventory().size()!=Count) Checkpoint();
        if (Shift->ended()) if (auto* PC=Cast<AWarehouseController>(GetWorld()->GetFirstPlayerController())) PC->PauseShelf();
    }
}
void AWarehouseGameMode::Handle(AForkliftPawn& Truck)
{
    if (!Shift) return;
    auto* Place=Truck.Fork->ClosestSocket();
    if (!Place){Message=TEXT("Подведите вилы к пазам палеты или ячейки"); return;}
    const std::string Address=TCHAR_TO_UTF8(*Place->Address);
    const auto Held=Shift->occupant("Fork");
    const auto Id=Held.empty()?Shift->occupant(Address):Held;
    if (Id.empty()){Message=TEXT("Ячейка свободна"); return;}
    warehouse::Alignment Pose{FVector::Dist(Truck.Fork->GetComponentLocation(),Place->GetActorLocation()),
        FMath::FindDeltaAngleDegrees(Truck.GetActorRotation().Yaw,Place->GetActorRotation().Yaw),Truck.Speed};
    auto R=Ledger->CommitMove(Id,Held.empty()?Address:"Fork",Held.empty()?"Fork":Address,Pose);
    using warehouse::Result;
    switch (R)
    {
        case Result::Moved:
            if (Held.empty()) Truck.MastDip=4.0;
            Message=Display(Id)+TEXT("   →   ")+(Held.empty()?FString(TEXT("на вилах")):Place->Address);
            break;
        case Result::Shipped: Message=TEXT("Отгружено ")+Display(Id); break;
        case Result::Staged: Message=TEXT("Сканер: ")+Display(Shift->inventory().at(Id).sku)+TEXT(". Груз доступен в зоне выдачи"); break;
        case Result::Occupied: Message=Place->Address+TEXT("   занято   ")+Display(Shift->occupant(Address)); break;
        case Result::Heavy: Message=FString::Printf(TEXT("Ярус допускает до %d кг"),(Held.empty()?Data.value("TruckKg"):Shift->bins().at(Address))); break;
        case Result::Alignment: Message=TEXT("Совместите вилы с пазами и затормозите"); break;
        case Result::Finished: Message=TEXT("Смена завершена"); break;
        default: Message=TEXT("Проверьте адрес операции"); break;
    }
    const bool changed=R==Result::Moved || R==Result::Staged || R==Result::Shipped;
    const TCHAR* Cue=R==Result::Shipped?TEXT("Dispatch"):R==Result::Staged || !changed?TEXT("Reject"):Held.empty()?TEXT("Lift"):TEXT("Place");
    FString Path=FString::Printf(TEXT("/Game/Warehouse/Audio/%s.%s"),Cue,Cue);
    if (auto* Sound=LoadObject<USoundBase>(nullptr,*Path)) UGameplayStatics::PlaySound2D(this,Sound);
    StampUntil=GetWorld()->GetTimeSeconds()+1.4;
    if (changed) Checkpoint();
    if (Shift->ended()) if (auto* PC=Cast<AWarehouseController>(GetWorld()->GetFirstPlayerController())) PC->PauseShelf();
}
bool AWarehouseGameMode::Checkpoint()
{
    if (!Shift) return false;
    auto* S=CastChecked<UWarehouseCheckpoint>(UGameplayStatics::CreateSaveGameObject(UWarehouseCheckpoint::StaticClass()));
    S->Generation=Generation+1; S->ElapsedMs=FMath::Clamp(int(Seconds*1000),Shift->elapsed()*1000,
        FMath::Min(Shift->elapsed()*1000+999,Data.value("ShiftSec")*1000));
    S->Ledger=Display(Shift->encode());
    if (auto* P=Cast<AForkliftPawn>(UGameplayStatics::GetPlayerPawn(this,0)))
    {S->TruckLocation=P->GetActorLocation(); S->Yaw=P->GetActorRotation().Yaw; S->ForkHeight=P->Height;}
    const TCHAR* Slot=S->Generation%2?TEXT("Advent12_CPP_A"):TEXT("Advent12_CPP_B");
    if (!UGameplayStatics::SaveGameToSlot(S,Slot,0)){Message=TEXT("Ошибка записи смены");return false;}
    Generation=S->Generation;
    return true;
}
void AWarehouseGameMode::NextShift()
{
    if (!Shift || !Shift->ended()) return;
    Shift->nextShift(); Seconds=0; Message=TEXT("Новая смена. Склад сохранён"); Refresh(); Checkpoint();
}
FString AWarehouseGameMode::Status() const
{
    if (!Shift) return TEXT("Проверьте таблицы смены");
    const int Limit=Data.value("ShiftSec");
    FString S=FString::Printf(TEXT("Смена %d    %02d:%02d / %02d:%02d    Очередь %d\nЗаказы %d / 2    ·    Перестановки %d"),
        Shift->index(),Shift->elapsed()/60,Shift->elapsed()%60,Limit/60,Limit%60,Shift->pending(),Shift->completed(),Shift->relocations());
    S+=OrderBook->ActiveLines();
    int Next=Limit;
    for (const auto& Order:Shift->orders()) if (Order.due>Shift->elapsed()) Next=FMath::Min(Next,Order.due);
    if (Shift->ended()) S+=Shift->completed()==2?TEXT("\nОба заказа собраны"):TEXT("\nВремя смены вышло");
    else if (Next<Limit) S+=FString::Printf(TEXT("\nСледующий заказ   %02d:%02d"),Next/60,Next%60);
    return S;
}
FString AWarehouseGameMode::Guidance(const AForkliftPawn& Truck) const
{
    if (!Shift || Shift->ended()) return {};
    const auto Held=Shift->occupant("Fork");
    FString S;
    int Kg=0;
    if (!Held.empty())
    {
        const auto& Pallet=Shift->inventory().at(Held);
        Kg=Data.mass.at(Pallet.sku);
        S=FString::Printf(TEXT("%s    %s    %d кг"),*Display(Held),*Display(Pallet.sku),Kg);
        if (Pallet.sku!=Pallet.label) S+=TEXT("   ! бирка ")+Display(Pallet.label);
        S+=FString::Printf(TEXT("\nСвободно    низ %d"),Shift->available(Kg,'L'));
        if (Kg>Data.value("UpperKg")) S+=TEXT("    /    только низ");
        else S+=FString::Printf(TEXT("    /    верх %d"),Shift->available(Kg,'U'));
    }
    else
    {
        S=Shift->elapsed()<Data.orders.front().due ? TEXT("Выберите полку для груза с приёмки") : TEXT("Заказ → поиск у стойки → выдача OUT");
    }
    if (auto* Site=Truck.PreviouslyAligned.Get())
    {
        const auto Address=std::string(TCHAR_TO_UTF8(*Site->Address));
        const auto Id=Shift->occupant(Address);
        S+=TEXT("\n◇  ")+Site->Address+TEXT("    ");
        const auto Bin=Shift->bins().find(Address);
        if (!Id.empty())
            S+=(Held.empty()?TEXT("E  взять   "):TEXT("Занято   "))+Display(Id)+TEXT("   ")+Display(Shift->inventory().at(Id).sku);
        else if (Bin!=Shift->bins().end())
            S+=FString::Printf(TEXT("до %d кг    %s"),Bin->second,Held.empty()?TEXT("Свободно"):Kg<=Bin->second?TEXT("E  поставить"):TEXT("Выберите нижний ярус"));
        else if (Address=="Dispatch") S+=Held.empty()?TEXT("Выдача"):TEXT("E  сверить с заказом");
        else S+=TEXT("Приёмка");
    }
    return S;
}
FString AWarehouseGameMode::Lookup(const FString& Query) const
{
    FString S;
    if (!Shift) return S;
    const auto Matches=Shift->search(TCHAR_TO_UTF8(*Query));
    const std::set<warehouse::Key> Selected(Matches.begin(),Matches.end());

    S=FString::Printf(TEXT("НАЙДЕНО    %d\n"),int(Matches.size()));
    if (Matches.empty()) return S+TEXT("Проверьте код или адрес\nОчистите поле для просмотра всего склада");
    for (const auto& Kind:Data.mass)
    {
        FString Entries;
        int Count=0;
        for (const auto& Id:Shift->locate(Kind.first))
        {
            if (!Selected.count(Id)) continue;
            ++Count;
            const auto& P=Shift->inventory().at(Id);
            Entries+=FString::Printf(TEXT("    %s     %s\n    Бирка %s    ·    %d кг%s\n"),*Display(Id),
                P.location=="Fork"?TEXT("на погрузчике"):*Display(P.location),*Display(P.label),Kind.second,
                P.label==P.sku?TEXT(""):TEXT("    ! Сверьте маркировку"));
        }
        if (Count) S+=FString::Printf(TEXT("%s    × %d\n"),*Display(Kind.first),Count)+Entries;
    }
    return S;
}
warehouse::Result UWarehouseLedger::CommitMove(const std::string& Id,const std::string& From,const std::string& To,warehouse::Alignment Pose)
{
    auto Result=State->move(Id,From,To,Pose);
    if (Result==warehouse::Result::Moved || Result==warehouse::Result::Shipped || Result==warehouse::Result::Staged)
        LocationChanged.Broadcast(Display(Id),Display(From),Display(State->inventory().at(Id).location));
    return Result;
}
FString UOrderBook::ActiveLines() const
{
    FString Text;
    for (const auto& Line:Ledger->State->orders())
        if (Line.due<=Ledger->State->elapsed())
            Text+=FString::Printf(TEXT("\n%s   %s   %d/%d"),*Display(Line.order),*Display(Line.sku),int(Line.shipped.size()),Line.quantity);
    return Text;
}
FString UOrderBook::TerminalLines() const
{
    FString Tape;
    for (const auto& Line:Ledger->State->orders())
    {
        if (Line.due>Ledger->State->elapsed()) continue;
        const int Filled=static_cast<int>(Line.shipped.size());
        Tape+=FString::Printf(TEXT("%s %d/%d%s   "),*Display(Line.sku),Filled,Line.quantity,
            Filled==Line.quantity?TEXT(" ✓"):TEXT(""));
    }
    return Tape.IsEmpty()?FString(TEXT("ПРИЁМКА    Заказ O1 в 00:30")):Tape;
}
