#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Components/SphereComponent.h"
#include "GameFramework/SaveGame.h"
#include "WarehouseShift.h"
#include "WarehouseWorld.generated.h"

class UBoxComponent;
class UTextRenderComponent;
class UInputAction;
class UInputMappingContext;

DECLARE_MULTICAST_DELEGATE_ThreeParams(FWarehouseLocationChanged,const FString&,const FString&,const FString&);

UCLASS()
class UWarehouseLedger : public UObject
{
    GENERATED_BODY()
public:
    TUniquePtr<warehouse::Shift> State;
    FWarehouseLocationChanged LocationChanged;
    warehouse::Result CommitMove(const std::string& Id,const std::string& From,const std::string& To,warehouse::Alignment Pose);
};
UCLASS()
class UOrderBook : public UObject
{
    GENERATED_BODY()
public:
    UPROPERTY() TObjectPtr<UWarehouseLedger> Ledger;
    FString ActiveLines() const;
    FString TerminalLines() const;
};
UCLASS()
class UWarehouseCheckpoint : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 DayId=12;
    UPROPERTY() int32 SchemaVersion=1;
    UPROPERTY() int32 ContentRevision=1;
    UPROPERTY() int32 Generation=0;
    UPROPERTY() FString Ledger;
    UPROPERTY() FVector TruckLocation=FVector(0,0,45);
    UPROPERTY() float Yaw=0;
    UPROPERTY() float ForkHeight=10;
    UPROPERTY() int32 ElapsedMs=0;
};

UCLASS(Abstract)
class ALocationBase : public AActor
{
    GENERATED_BODY()
public:
    ALocationBase();
    void Mark(const FString& Address, const FColor& Color);
    FString Address;
    UPROPERTY() TObjectPtr<USphereComponent> Socket;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Sign;
};
UCLASS()
class AReceivingBay : public ALocationBase { GENERATED_BODY() };
UCLASS()
class AStorageBin : public ALocationBase { GENERATED_BODY() };
UCLASS()
class ADispatchBay : public ALocationBase { GENERATED_BODY() };

UCLASS()
class APalletActor : public AActor
{
    GENERATED_BODY()
public:
    APalletActor();
    void Mark(const FString& Id, const FString& Label, bool IsLamp);
private:
    UPROPERTY() TObjectPtr<UTextRenderComponent> Tag;
};

UCLASS()
class UForkComponent : public USphereComponent
{
    GENERATED_BODY()
public:
    UForkComponent();
    ALocationBase* ClosestSocket() const;
};

UCLASS()
class AForkliftPawn : public APawn
{
    GENERATED_BODY()
public:
    AForkliftPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    double Drive=0, Turn=0, Lift=0, Speed=0, Height=10;
    bool Brake=false;
    double MastDip=0;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Tines;
    void Stop();
    UPROPERTY() TObjectPtr<UForkComponent> Fork;
    UPROPERTY() TObjectPtr<class UAudioComponent> Hydraulic;
    TWeakObjectPtr<ALocationBase> PreviouslyAligned;
};

UCLASS()
class AWarehouseController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void SetupInputComponent() override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool TerminalOpen=false;
    FString Search;
    void CloseTerminal();
    void PauseShelf();
    void CloseShelf();
private:
    void Handle();
    void Terminal();
    void Drive(const struct FInputActionValue& Value);
    void Turn(const struct FInputActionValue& Value);
    void Lift(const struct FInputActionValue& Value);
    void Brake(const struct FInputActionValue& Value);
    UPROPERTY() TObjectPtr<UInputMappingContext> Context;
    TSharedPtr<class SWidget> Overlay, TerminalWidget, PauseWidget;
};

UCLASS()
class AWarehouseGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AWarehouseGameMode();
    virtual void InitGame(const FString& MapName,const FString& Options,FString& Error) override;
    virtual void StartPlay() override;
    virtual void RestartPlayer(AController* Player) override;
    virtual void Tick(float Delta) override;
    void Handle(AForkliftPawn& Truck);
    bool Checkpoint();
    void NextShift();
    FString Status() const;
    FString Guidance(const AForkliftPawn& Truck) const;
    FString Lookup(const FString& Query) const;
    warehouse::Tables Data;
    UPROPERTY() TObjectPtr<UWarehouseLedger> Ledger;
    UPROPERTY() TObjectPtr<UOrderBook> OrderBook;
    warehouse::Shift* Shift=nullptr;
    FString Message;
    double StampUntil=0;
    const FVector TerminalPosition = FVector(0,-240,0);
private:
    void Refresh();
    void BuildFloor();
    double Seconds=0;
    int32 Generation=0;
    FVector StartAt=FVector(0,0,45);
    float StartYaw=0, StartHeight=10;
    UPROPERTY() TMap<FString,TObjectPtr<ALocationBase>> Locations;
    UPROPERTY() TMap<FString,TObjectPtr<APalletActor>> Loads;
};
