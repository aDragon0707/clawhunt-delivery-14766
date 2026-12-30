#include "BayLab.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "RHITypes.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, BayLab, "BayLab");
DEFINE_LOG_CATEGORY_STATIC(LogHarbor, Log, All);

bay::Course UBayLabPreset::Settings() const
{
    return {{DuskSeconds,RainSeconds},{DuskHalfWidth,RainHalfWidth},{1.,RainGrip},CarrySeconds};
}

ABayLabMode::ABayLabMode()
{
    DefaultPawnClass=APawn::StaticClass();
    PlayerControllerClass=ABayLabPlayer::StaticClass();
    HUDClass=ABayLabHUD::StaticClass();
    Driver=CreateDefaultSubobject<UBayLabDrive>(TEXT("CoastalDrive"));
}

UBayLabDrive::UBayLabDrive()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UBayLabDrive::BeginPlay()
{
    Super::BeginPlay();
    bBatch=FParse::Param(FCommandLine::Get(),TEXT("BayBatch"));
    const auto* Preset=LoadObject<UBayLabPreset>(nullptr,TEXT("/Game/Harbor/Course.Course"));
    bReady=Preset!=nullptr;
    if(Preset)Game.settings=Preset->Settings();
    UE_LOG(LogHarbor,Display,TEXT("BAY_BEGIN project=BayLab world=%s preset=%d batch=%d"),
        *GetWorld()->GetMapName(),int32(bReady),int32(bBatch));
    bTour=FParse::Param(FCommandLine::Get(),TEXT("BayTour"));
    bCapture=FParse::Param(FCommandLine::Get(),TEXT("BayCapture"));
    if(bTour)bPassed=bReady&&GetWorld()->GetMapName().EndsWith(TEXT("Survey"));
    if(!bReady)UE_LOG(LogHarbor,Error,TEXT("Missing Course asset. Run BayLabMake in a clean copy."));
    if(bBatch)
    {
        bPassed=bReady&&GetWorld()->GetMapName().EndsWith(TEXT("Survey"));
        
    }
}

void UBayLabDrive::TickComponent(float Delta,ELevelTick Kind,FActorComponentTickFunction* ThisTick)
{
    Super::TickComponent(Delta,Kind,ThisTick);
    if(bEnded)return;
    if(bBatch)
    {
        Game.tick(.125,1,16);
        TArray<uint32> Image;
        Image.SetNumZeroed(bay::Width*bay::Height);
        Game.paint(Image.GetData());
        bPassed&=Game.pose.wet&&Game.pose.s>3.99&&Game.pose.s<4.01&&Image[0]!=0;
        bEnded=true;
        UE_LOG(LogHarbor,Display,TEXT("BAY_RESULT project=BayLab pass=%d"),int32(bPassed));
        FPlatformMisc::RequestExitWithStatus(false,bPassed?0:1);
        return;
    }
    APlayerController* Pad=GetWorld()->GetFirstPlayerController();
    if(!Pad||(bTour&&!bPrepared))return;
    const unsigned Holds=unsigned(Pad->IsInputKeyDown(EKeys::W))|
        (unsigned(Pad->IsInputKeyDown(EKeys::S))<<1)|
        (unsigned(Pad->IsInputKeyDown(EKeys::A))<<2)|
        (unsigned(Pad->IsInputKeyDown(EKeys::D))<<3);
    const unsigned Edges=(unsigned(Pad->WasInputKeyJustPressed(EKeys::Enter))<<4)|
        (unsigned(Pad->WasInputKeyJustPressed(EKeys::P))<<5)|
        (unsigned(Pad->WasInputKeyJustPressed(EKeys::R))<<6)|
        (unsigned(Pad->WasInputKeyJustPressed(EKeys::T))<<7);
    Game.tick(Delta,Holds,Edges);
    if(bTour)
    {
        bPrepared=false;
        bPassed&=(Holds|Edges)==Expected;
        if(Frame==54)bPassed&=Game.pose.wet&&Game.pose.s>7.9&&Game.pose.s<8.1&&Game.pose.x>1.9&&Game.pose.x<2.1;
        if(Frame==70)bPassed&=!Game.pose.wet&&Game.pose.x==0&&Game.pose.s==0;
        if(Frame==16||Frame==54||Frame==70)
        {
            UE_LOG(LogHarbor,Display,TEXT("BAY_TOUR frame=%d s=%.3f x=%.3f rain=%d pass=%d"),Frame,Game.pose.s,Game.pose.x,int32(Game.pose.wet),int32(bPassed));
            if(bCapture)
            {
                const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("BayQA")/FString::Printf(TEXT("Survey%d.png"),Frame));
                FScreenshotRequest::RequestScreenshot(File,false,false);
            }
        }
        if(++Frame==85)
        {
            bEnded=true;
            UE_LOG(LogHarbor,Display,TEXT("BAY_TOUR_DONE pass=%d"),int32(bPassed));
            FPlatformMisc::RequestExitWithStatus(false,bPassed?0:1);
        }
    }
    if(!GIsEditor&&Pad->WasInputKeyJustPressed(EKeys::Escape))
        FPlatformMisc::RequestExit(false);
}

void ABayLabPlayer::PreProcessInput(const float DeltaTime,const bool bGamePaused)
{
    Super::PreProcessInput(DeltaTime,bGamePaused);
    const auto* Host=GetWorld()->GetAuthGameMode<ABayLabMode>();
    if(!Host||!Host->Driver||!Host->Driver->bTour||Host->Driver->bEnded)return;
    auto& Tour=*Host->Driver;
    const unsigned Buttons=(Tour.Frame>=20&&Tour.Frame<50?9u:0u)|(Tour.Frame==20?16u:0u)|(Tour.Frame==65?64u:0u);
    Tour.bPrepared=true;
    Tour.Expected=Buttons;
    const FKey Keys[]={EKeys::W,EKeys::S,EKeys::A,EKeys::D,EKeys::Enter,EKeys::P,EKeys::R};
    for(unsigned I=0;I<7;++I)
    {
        const unsigned Bit=1u<<I;
        if((PreviousButtons^Buttons)&Bit)
        {
            const bool Down=(Buttons&Bit)!=0;
            InputKey(FInputKeyEventArgs::CreateSimulated(Keys[I],Down?IE_Pressed:IE_Released,Down?1.f:0.f));
        }
    }
    PreviousButtons=Buttons;
}

void ABayLabHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Mode=GetWorld()->GetAuthGameMode<ABayLabMode>();
    if(!Mode||!Mode->Driver||!Canvas||Mode->Driver->bBatch)return;
    constexpr int32 W=bay::Width,H=bay::Height;
    if(!Screen)
    {
        Screen=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
        if(!Screen)return;
        Screen->NeverStream=true;
        Screen->SRGB=true;
        Screen->Filter=TF_Nearest;
        Screen->UpdateResource();
    }
    // Regions and bytes must outlive the render command, even on the last frame.
    if(Screen->GetResource())
    {
        auto* Data=static_cast<uint8*>(FMemory::Malloc(SIZE_T(W)*H*4));
        Mode->Driver->Game.paint(reinterpret_cast<bay::Ink*>(Data));
        static const FUpdateTextureRegion2D Region(0,0,0,0,W,H);
        Screen->UpdateTextureRegions(0,1,&Region,W*4,4,Data,
            [](uint8* Bytes,const FUpdateTextureRegion2D*){FMemory::Free(Bytes);});
        const float Fit=FMath::Min(float(Canvas->SizeX)/W,float(Canvas->SizeY)/H);
        DrawRect(FLinearColor::Black,0,0,float(Canvas->SizeX),float(Canvas->SizeY));
        DrawTexture(Screen.Get(),(Canvas->SizeX-Fit*W)*.5f,(Canvas->SizeY-Fit*H)*.5f,
            Fit*W,Fit*H,0,0,1,1,FLinearColor::White,BLEND_Opaque);
    }
}

UBayLabMakeCommandlet::UBayLabMakeCommandlet()
{
    IsClient=false; IsServer=false; IsEditor=true; LogToConsole=true;
}

int32 UBayLabMakeCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
    const FString Folder=FPaths::ProjectContentDir()/TEXT("Harbor");
    if(!IFileManager::Get().MakeDirectory(*Folder,true))return 2;
    auto Save=[](UPackage* Package,UObject* Asset,const FString& Path)
    {
        FSavePackageArgs Args;
        Args.TopLevelFlags=RF_Public|RF_Standalone;
        Args.SaveFlags=SAVE_NoError;
        const bool bOK=UPackage::SavePackage(Package,Asset,*Path,Args);
        UE_LOG(LogHarbor,Display,TEXT("BAY_ASSET %s saved=%d"),*Package->GetName(),int32(bOK));
        return bOK;
    };
    const FString AssetFile=Folder/TEXT("Course.uasset");
    if(!IFileManager::Get().FileExists(*AssetFile))
    {
        UPackage* Package=CreatePackage(TEXT("/Game/Harbor/Course"));
        auto* Spec=NewObject<UBayLabPreset>(Package,TEXT("Course"),RF_Public|RF_Standalone);
        if(!Save(Package,Spec,AssetFile))return 3;
    }
    for(const TCHAR* MapName:{TEXT("Survey")})
    {
        const FString MapFile=Folder/(FString(MapName)+TEXT(".umap"));
        if(IFileManager::Get().FileExists(*MapFile))continue;
        UPackage* Package=CreatePackage(*(FString(TEXT("/Game/Harbor/"))+MapName));
        UWorld* LevelWorld=UWorld::CreateWorld(EWorldType::Editor,false,FName(MapName),Package);
        if(!LevelWorld)return 4;
        LevelWorld->SetFlags(RF_Public|RF_Standalone);
        LevelWorld->GetWorldSettings()->DefaultGameMode=ABayLabMode::StaticClass();
        APlayerStart* Start=LevelWorld->SpawnActor<APlayerStart>(FVector(0,0,100),FRotator::ZeroRotator);
        const bool bSaved=Start&&Save(Package,LevelWorld,MapFile);
        LevelWorld->DestroyWorld(false);
        if(!bSaved)return 5;
    }
    UE_LOG(LogHarbor,Display,TEXT("BAY_ASSETS_READY BayLab"));
    return 0;
#else
    return 1;
#endif
}

