#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Engine/DataAsset.h"
#include "Commandlets/Commandlet.h"
#include "Sim/Session.h"
#include "BayLight.generated.h"

UCLASS()
class UBayLightPreset : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Course") int32 DuskSeconds = 66;
    UPROPERTY(EditAnywhere, Category="Course") int32 RainSeconds = 70;
    UPROPERTY(EditAnywhere, Category="Course") double DuskHalfWidth = 2.8;
    UPROPERTY(EditAnywhere, Category="Course") double RainHalfWidth = 2.35;
    UPROPERTY(EditAnywhere, Category="Course") double RainGrip = .73;
    UPROPERTY(EditAnywhere, Category="Course") int32 CarrySeconds = 3;
    bay::Course Settings() const;
};

UCLASS()
class UBayLightDrive : public UActorComponent
{
    GENERATED_BODY()
public:
    UBayLightDrive();
    virtual void BeginPlay() override;
    virtual void TickComponent(float Delta, ELevelTick Kind, FActorComponentTickFunction* ThisTick) override;
    bay::Session Game;
    bool bBatch=false;
    bool bReady=false;
    bool bEnded=false;
    int32 Scenario=0;
    bool bPassed=true;
    // Development-only, step-by-step keyboard trial. Idle intervals consume no race time.
    FString Attempt;
    int32 StepId=0;
    int32 Remaining=24;
    int32 Requested=24;
    double LastInputAt=0;
    bool bTrial=false;
    unsigned TrialButtons();
    void ObserveTrial(unsigned Observed);
    bool bPilot=false;
    bool bCapture=false;
    bool bPrepared=false;
    int32 Frame=-24;
    int32 Cursor=0;
    int32 WaitTicks=0;
    unsigned Expected=0;
    unsigned Sent=0;
    int32 TapeId() const;
    unsigned PrepareKeys();
    void CheckPlayer(unsigned Observed);
    void Capture(const TCHAR* Name);
    int32 LastGate=-1;
    bay::Mode LastMode=bay::Mode::Brief;
};

// The automated player uses the same PlayerInput state as ordinary keyboard play.
UCLASS()
class ABayLightPlayer : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void PreProcessInput(const float DeltaTime,const bool bGamePaused) override;
    unsigned PreviousButtons=0;
};

UCLASS()
class ABayLightHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Screen;
};

UCLASS()
class ABayLightMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ABayLightMode();
    UPROPERTY(VisibleAnywhere, Category="Race") TObjectPtr<UBayLightDrive> Driver;
};

UCLASS()
class UBayLightMakeCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UBayLightMakeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
