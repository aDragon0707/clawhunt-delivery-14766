#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Engine/DataAsset.h"
#include "Commandlets/Commandlet.h"
#include "Sim/Session.h"
#include "BayLab.generated.h"

UCLASS()
class UBayLabPreset : public UDataAsset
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
class UBayLabDrive : public UActorComponent
{
    GENERATED_BODY()
public:
    UBayLabDrive();
    virtual void BeginPlay() override;
    virtual void TickComponent(float Delta, ELevelTick Kind, FActorComponentTickFunction* ThisTick) override;
    bay::Session Game;
    bool bBatch=false;
    bool bReady=false;
    bool bEnded=false;
    int32 Frame=0;
    bool bTour=false;
    bool bPrepared=false;
    bool bCapture=false;
    unsigned Expected=0;
    bool bPassed=true;
};

// The automated player uses the same PlayerInput state as ordinary keyboard play.
UCLASS()
class ABayLabPlayer : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void PreProcessInput(const float DeltaTime,const bool bGamePaused) override;
    unsigned PreviousButtons=0;
};

UCLASS()
class ABayLabHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Screen;
};

UCLASS()
class ABayLabMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ABayLabMode();
    UPROPERTY(VisibleAnywhere, Category="Race") TObjectPtr<UBayLabDrive> Driver;
};

UCLASS()
class UBayLabMakeCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UBayLabMakeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
