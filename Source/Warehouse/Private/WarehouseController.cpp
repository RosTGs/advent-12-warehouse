#include "WarehouseWorld.h"
#include "TerminalStyle.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Widgets/Input/SButton.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBox.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

// Slate stamps __FILE__ into widgets. Keep the Shipping diagnostic path portable.
#if UE_BUILD_SHIPPING
#line 27 "WarehouseController.cpp"
#endif
void AWarehouseController::SetupInputComponent()
{
    Super::SetupInputComponent();
    auto* Input=CastChecked<UEnhancedInputComponent>(InputComponent);
    Context=NewObject<UInputMappingContext>(this,TEXT("IMC_Warehouse"));
    auto Action=[&](FName Name,EInputActionValueType ValueType){
        auto* A=NewObject<UInputAction>(Context,Name);
        A->ValueType=ValueType;
        return A;
    };
    auto Axis=[&](FName Name,FKey Plus,FKey Minus,auto Handler){
        auto* A=Action(Name,EInputActionValueType::Axis1D);
        Context->MapKey(A,Plus);
        Context->MapKey(A,Minus).Modifiers.Add(NewObject<UInputModifierNegate>(Context));
        Input->BindAction(A,ETriggerEvent::Triggered,this,Handler);
        Input->BindAction(A,ETriggerEvent::Completed,this,Handler);
    };
    Axis(TEXT("IA_Drive"),EKeys::W,EKeys::S,&AWarehouseController::Drive);
    Axis(TEXT("IA_Steer"),EKeys::D,EKeys::A,&AWarehouseController::Turn);
    Axis(TEXT("IA_Lift"),EKeys::Up,EKeys::Down,&AWarehouseController::Lift);
    auto* B=Action(TEXT("IA_Brake"),EInputActionValueType::Boolean);
    Context->MapKey(B,EKeys::SpaceBar);
    Input->BindAction(B,ETriggerEvent::Triggered,this,&AWarehouseController::Brake);
    Input->BindAction(B,ETriggerEvent::Completed,this,&AWarehouseController::Brake);
    auto* H=Action(TEXT("IA_Handle"),EInputActionValueType::Boolean);
    Context->MapKey(H,EKeys::E);
    Input->BindAction(H,ETriggerEvent::Started,this,&AWarehouseController::Handle);
    auto* Pause=Action(TEXT("IA_Pause"),EInputActionValueType::Boolean);
    Context->MapKey(Pause,EKeys::Escape);
    Input->BindAction(Pause,ETriggerEvent::Started,this,&AWarehouseController::PauseShelf);
    auto* T=Action(TEXT("IA_Terminal"),EInputActionValueType::Boolean);
    Context->MapKey(T,EKeys::Tab);
    Input->BindAction(T,ETriggerEvent::Started,this,&AWarehouseController::Terminal);
    if (auto* Sub=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        Sub->AddMappingContext(Context,0);
}
void AWarehouseController::Drive(const FInputActionValue& V){if (auto* P=Cast<AForkliftPawn>(GetPawn())) P->Drive=TerminalOpen?0:V.Get<float>();}
void AWarehouseController::Turn(const FInputActionValue& V){if (auto* P=Cast<AForkliftPawn>(GetPawn())) P->Turn=TerminalOpen?0:V.Get<float>();}
void AWarehouseController::Lift(const FInputActionValue& V){if (auto* P=Cast<AForkliftPawn>(GetPawn())) P->Lift=TerminalOpen?0:V.Get<float>();}
void AWarehouseController::Brake(const FInputActionValue& V){if (auto* P=Cast<AForkliftPawn>(GetPawn())) P->Brake=V.Get<bool>();}
void AWarehouseController::Handle()
{
    auto* P=Cast<AForkliftPawn>(GetPawn());
    if (!TerminalOpen && P) if (auto* M=GetWorld()->GetAuthGameMode<AWarehouseGameMode>()) M->Handle(*P);
}
namespace
{
class SWarehouseTerminal : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SWarehouseTerminal) {}
        SLATE_ARGUMENT(AWarehouseController*, Controller)
    SLATE_END_ARGS()
    TSharedPtr<SEditableTextBox> Search;
    AWarehouseGameMode* Mode() const
    {
        return PC.IsValid()?PC->GetWorld()->GetAuthGameMode<AWarehouseGameMode>():nullptr;
    }
    void RefreshMatches() const
    {
        auto* M=Mode();
        if (!M || !M->Shift) return;
        if (LastTick==M->Shift->elapsed() && LastSearch==PC->Search) return;
        LastTick=M->Shift->elapsed();
        LastSearch=PC->Search;
        Selected.Reset();
        if (!LastSearch.IsEmpty())
        {
            for (const auto& Id:M->Shift->search(TCHAR_TO_UTF8(*LastSearch)))
            {
                const auto& Pallet=M->Shift->inventory().at(Id);
                Selected.Add(UTF8_TO_TCHAR(Pallet.location.c_str()));
            }
        }
        Result=FText::FromString(M->Lookup(LastSearch));
    }
    FSlateColor Lamp(const FString& Address) const
    {
        RefreshMatches();
        auto* M=Mode();
        if (Selected.Contains(Address)) return WarehouseStyle::Gold;
        return M && M->Shift && !M->Shift->occupant(TCHAR_TO_UTF8(*Address)).empty()?WarehouseStyle::Mint:WarehouseStyle::Sea;
    }
    TSharedRef<SWidget> Indicator(const FString& Address)
    {
        return SNew(SBox).WidthOverride(28).HeightOverride(8)
            [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor_Lambda([this,Address]{return Lamp(Address);})];
    }
    TSharedRef<SWidget> Cell(const FString& Key)
    {
        const FString Low=Key+TEXT("-L"), High=Key+TEXT("-U");
        return SNew(SBorder).Padding(2).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
          .BorderBackgroundColor_Lambda([this,Low,High]{
              RefreshMatches();
              return FSlateColor(Selected.Contains(Low)||Selected.Contains(High)?WarehouseStyle::Gold:WarehouseStyle::Sea);
          })
          [SNew(SBorder).Padding(6).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(WarehouseStyle::Deck)
           [SNew(SVerticalBox)
           +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
              [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",16)).ColorAndOpacity(WarehouseStyle::Ink).Text(FText::FromString(Key))]
           +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,5,0,1)
              [SNew(SHorizontalBox)
               +SHorizontalBox::Slot().AutoWidth().Padding(4,0)[Indicator(Low)]
               +SHorizontalBox::Slot().AutoWidth().Padding(4,0)[Indicator(High)]]]];
    }
    void Construct(const FArguments& A)
    {
        PC=A._Controller;
        const auto* M=Mode();
        TSharedRef<SVerticalBox> Grid=SNew(SVerticalBox);
        if (M && M->Shift)
        {
            for (int R=0;R<M->Data.value("Rows");++R)
            {
                TSharedRef<SHorizontalBox> Row=SNew(SHorizontalBox);
                for (int I=1;I<=M->Data.value("Sections");++I)
                {
                    FString Key=FString::Chr(TCHAR('A'+R))+FString::Printf(TEXT("%02d"),I);
                    Row->AddSlot().FillWidth(1).Padding(2)[Cell(Key)];
                }
                Grid->AddSlot().AutoHeight()[Row];
            }
        }
        const auto* Paper=FCoreStyle::Get().GetBrush("WhiteBrush");
        ChildSlot[SNew(SBox).WidthOverride(512)
        [SNew(SBorder).BorderImage(Paper).BorderBackgroundColor(WarehouseStyle::Deck).Padding(20,14)
            [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",20)).ColorAndOpacity(WarehouseStyle::Gold).Text(FText::FromString(TEXT("///   ")))]
                +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",20)).ColorAndOpacity(WarehouseStyle::Ink).Text(FText::FromString(TEXT("ТЕРМИНАЛ")))]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Esc  к машине")))
                    .OnClicked_Lambda([this]{if(PC.IsValid()) PC->CloseTerminal();return FReply::Handled();})]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,8)[SNew(SBorder).BorderImage(Paper).BorderBackgroundColor(WarehouseStyle::Shade).Padding(10,6)
                [SNew(STextBlock).ColorAndOpacity(WarehouseStyle::Mint).Font(FCoreStyle::GetDefaultFontStyle("Bold",13)).Text_Lambda([this]{
                    auto* WorldMode=Mode();
                    return WorldMode && WorldMode->OrderBook?FText::FromString(WorldMode->OrderBook->TerminalLines()):FText::GetEmpty();})]]
            +SVerticalBox::Slot().AutoHeight()[SNew(SBorder).Padding(3).BorderImage(Paper).BorderBackgroundColor(WarehouseStyle::Gold)
                [SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1)[SAssignNew(Search,SEditableTextBox)
                    .HintText(FText::FromString(TEXT("Поиск по SKU, ID или адресу    ·    LAMP / P01 / C03")))
                    .OnTextChanged_Lambda([this](const FText& T){if (PC.IsValid()) PC->Search=T.ToString();})]
                +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT(" × ")))
                    .OnClicked_Lambda([this]{Search->SetText(FText::GetEmpty());return FReply::Handled().SetUserFocus(Search.ToSharedRef());})]]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,10).HAlign(HAlign_Center)
                [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",13)).ColorAndOpacity(WarehouseStyle::Mint)
                 .Text(FText::FromString(TEXT("L   НИЗ   1000 кг           U   ВЕРХ   500 кг")))]
            +SVerticalBox::Slot().AutoHeight()[Grid]
            +SVerticalBox::Slot().AutoHeight().Padding(0,8).HAlign(HAlign_Center)[SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).ColorAndOpacity(WarehouseStyle::Dim).Text(FText::FromString(TEXT("Свободно      ")))]
                +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).ColorAndOpacity(WarehouseStyle::Mint).Text(FText::FromString(TEXT("Занято      ")))]
                +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).ColorAndOpacity(WarehouseStyle::Gold).Text(FText::FromString(TEXT("Выборка")))]]
            +SVerticalBox::Slot().AutoHeight()[SNew(SBorder).BorderImage(Paper).BorderBackgroundColor(WarehouseStyle::Shade).Padding(12)
                [SNew(SBox).HeightOverride(164)[SNew(SScrollBox)+SScrollBox::Slot()
                    [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",14)).ColorAndOpacity(WarehouseStyle::Ink)
                     .Text_Lambda([this]{RefreshMatches();return Result;})]]]]
            ]]];
    }
    virtual FReply OnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E) override
    {
        if (E.GetKey()==EKeys::Escape && PC.IsValid()){PC->CloseTerminal(); return FReply::Handled();}
        return SCompoundWidget::OnPreviewKeyDown(G,E);
    }
private:
    TWeakObjectPtr<AWarehouseController> PC;
    mutable int LastTick=-1;
    mutable FString LastSearch;
    mutable TSet<FString> Selected;
    mutable FText Result;
};
}
namespace
{
class SShiftHUD : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SShiftHUD) {}
        SLATE_ARGUMENT(AWarehouseController*, Controller)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        PC=Args._Controller;
        ChildSlot[SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(16)
        [SNew(SBorder).Padding(15).BorderBackgroundColor(FLinearColor(.02f,.09f,.12f,.96f))
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",18))
            .ColorAndOpacity(FLinearColor(.98f,.65f,.18f)).Text(FText::FromString(TEXT("СКЛАД    /    ДВА ЗАКАЗА ЗА 8 МИНУТ")))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,6)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",13)).Text(this,&SShiftHUD::Details)]
        +SVerticalBox::Slot().AutoHeight().Padding(0,4)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",14))
            .ColorAndOpacity(FLinearColor(.21f,.90f,.83f)).Text_Lambda([this]{
                auto* M=PC.IsValid()?PC->GetWorld()->GetAuthGameMode<AWarehouseGameMode>():nullptr;
                auto* P=PC.IsValid()?Cast<AForkliftPawn>(PC->GetPawn()):nullptr;
                return M&&P?FText::FromString(M->Guidance(*P)):FText::GetEmpty();
            })]
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",10))
            .Text(FText::FromString(TEXT("W/S ход   A/D руль   Space тормоз   ↑/↓ вилы   E груз\nTab у терминала   Esc пауза")))]
        ]]];
    }
private:
    FText Details() const
    {
        if (!PC.IsValid()) return FText::GetEmpty();
        auto* M=PC->GetWorld()->GetAuthGameMode<AWarehouseGameMode>();
        auto* P=Cast<AForkliftPawn>(PC->GetPawn());
        if (!M || !P) return FText::GetEmpty();
        FString S=M->Status()+FString::Printf(TEXT("\nВилы %.0f см   ·   верх до %d кг"),P->Height,M->Data.value("UpperKg"));
        if (!M->Message.IsEmpty()) S+=(M->StampUntil>PC->GetWorld()->GetTimeSeconds()?FString(TEXT("\n◆   ")):FString(TEXT("\n")))+M->Message;
        return FText::FromString(S);
    }
    TWeakObjectPtr<AWarehouseController> PC;
};
}
void AWarehouseController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    if (!GEngine || !GEngine->GameViewport) return;
    Overlay=SNew(SShiftHUD).Controller(this);
    GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef());
    auto* M=GetWorld()->GetAuthGameMode<AWarehouseGameMode>();
    if (M && M->Shift && M->Shift->ended()) PauseShelf();
}
void AWarehouseController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (TerminalOpen) CloseTerminal();
    if (PauseWidget) CloseShelf();
    if (Overlay && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
    Super::EndPlay(Reason);
}
void AWarehouseController::Terminal()
{
    if (TerminalOpen){CloseTerminal(); return;}
    auto* M=GetWorld()->GetAuthGameMode<AWarehouseGameMode>();
    auto* P=Cast<AForkliftPawn>(GetPawn());
    if (!P || !M || !GEngine || !GEngine->GameViewport) return;
    if (FVector::Dist2D(P->GetActorLocation(),M->TerminalPosition)>215){M->Message=TEXT("Терминал у стойки рядом с приёмкой"); return;}
    TerminalOpen=true;
    Search.Reset();
    P->Stop();
    auto Panel=SNew(SWarehouseTerminal).Controller(this);
    TerminalWidget=SNew(SVerticalBox)+SVerticalBox::Slot().VAlign(VAlign_Center).HAlign(HAlign_Right).Padding(24)[Panel];
    GEngine->GameViewport->AddViewportWidgetContent(TerminalWidget.ToSharedRef(),5);
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(Panel->Search);
    SetInputMode(Mode);
    bShowMouseCursor=true;
}
void AWarehouseController::CloseTerminal()
{
    if (TerminalWidget && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(TerminalWidget.ToSharedRef());
    TerminalWidget.Reset();
    TerminalOpen=false;
    bShowMouseCursor=false;
    SetInputMode(FInputModeGameOnly());
}
void AWarehouseController::CloseShelf()
{
    if (PauseWidget && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(PauseWidget.ToSharedRef());
    PauseWidget.Reset(); SetPause(false); SetInputMode(FInputModeGameOnly()); bShowMouseCursor=false;
}
void AWarehouseController::PauseShelf()
{
    if (!GEngine || !GEngine->GameViewport || PauseWidget) return;
    if (TerminalOpen) CloseTerminal();
    auto* M=GetWorld()->GetAuthGameMode<AWarehouseGameMode>();
    if (!M || !M->Shift) return;
    if (auto* P=Cast<AForkliftPawn>(GetPawn())) P->Stop();
    const bool End=M->Shift->ended();
    SetPause(true); bShowMouseCursor=true;
    PauseWidget=SNew(SVerticalBox)+SVerticalBox::Slot().VAlign(VAlign_Center).HAlign(HAlign_Center)
    [SNew(SBorder).Padding(28)[SNew(SVerticalBox)
      +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(End?TEXT("ИТОГ СМЕНЫ"):TEXT("ПАУЗА")))]
      +SVerticalBox::Slot().AutoHeight().Padding(0,12)[SNew(STextBlock).Text(FText::FromString(M->Status()))]
      +SVerticalBox::Slot().AutoHeight()[SNew(SButton).Text(FText::FromString(End?TEXT("Следующая смена"):TEXT("Продолжить")))
        .OnClicked_Lambda([this,M,End]{CloseShelf();if(End) M->NextShift();return FReply::Handled();})]
      +SVerticalBox::Slot().AutoHeight().Padding(0,6)[SNew(SButton).Text(FText::FromString(TEXT("Сохранить и выйти")))
        .OnClicked_Lambda([this,M]{if(M->Checkpoint()) UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);return FReply::Handled();})]
    ]];
    GEngine->GameViewport->AddViewportWidgetContent(PauseWidget.ToSharedRef(),8);
    SetInputMode(FInputModeUIOnly());
}
