#include "BayLight.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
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

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, BayLight, "BayLight");
DEFINE_LOG_CATEGORY_STATIC(LogHarbor, Log, All);

bay::Course UBayLightPreset::Settings() const
{
    return {{DuskSeconds,RainSeconds},{DuskHalfWidth,RainHalfWidth},{1.,RainGrip},CarrySeconds};
}

ABayLightMode::ABayLightMode()
{
    DefaultPawnClass=APawn::StaticClass();
    PlayerControllerClass=ABayLightPlayer::StaticClass();
    HUDClass=ABayLightHUD::StaticClass();
    Driver=CreateDefaultSubobject<UBayLightDrive>(TEXT("CoastalDrive"));
}

UBayLightDrive::UBayLightDrive()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UBayLightDrive::BeginPlay()
{
    Super::BeginPlay();
    bBatch=FParse::Param(FCommandLine::Get(),TEXT("BayBatch"));
    const auto* Preset=LoadObject<UBayLightPreset>(nullptr,TEXT("/Game/Harbor/Course.Course"));
    bReady=Preset!=nullptr;
    if(Preset)Game.race.course=Preset->Settings();
    UE_LOG(LogHarbor,Display,TEXT("BAY_BEGIN project=BayLight world=%s preset=%d batch=%d"),
        *GetWorld()->GetMapName(),int32(bReady),int32(bBatch));
    bPilot=FParse::Param(FCommandLine::Get(),TEXT("BayPilot"));
    bCapture=FParse::Param(FCommandLine::Get(),TEXT("BayCapture"));
#if !UE_BUILD_SHIPPING
    if(!bPilot&&!bBatch&&FParse::Value(FCommandLine::Get(),TEXT("BayAttempt="),Attempt))
    {
        FGuid Id;
        if(Attempt.Len()!=32||!FGuid::ParseExact(Attempt,EGuidFormats::Digits,Id)||
           !bReady||!GetWorld()->GetMapName().EndsWith(TEXT("Breakwater")))
        {
            bEnded=true;
            FPlatformMisc::RequestExitWithStatus(false,3);
            return;
        }
        bTrial=true;
        bCapture=true;
        LastInputAt=FPlatformTime::Seconds();
    }
#endif
    if(bPilot)
    {
        Scenario=bCapture?4:0;
        bPassed=bReady&&GetWorld()->GetMapName().EndsWith(TEXT("Breakwater"));
    }
    if(!bReady)UE_LOG(LogHarbor,Error,TEXT("Missing Course asset. Run BayLightMake in a clean copy."));
    if(bBatch)
    {
        bPassed=bReady&&GetWorld()->GetMapName().EndsWith(TEXT("TimingLab"));
        Game.startTape(0);
    }
}

void UBayLightDrive::TickComponent(float Delta,ELevelTick Kind,FActorComponentTickFunction* ThisTick)
{
    Super::TickComponent(Delta,Kind,ThisTick);
    if(bEnded)return;
    if(bBatch)
    {
        // Use the live actor component in the test world. A fixed input interval is independent of the render clock.
        auto& Tape=Game.replay;
        for(int32 I=0;I<60&&!Tape.done();++I)
        {
            const int32 SavedIndex=Tape.index;
            const bool bTrace=Tape.next(Game.race);
            const auto& Run=Game.race;
            if(bTrace||SavedIndex!=Tape.index)
                UE_LOG(LogHarbor,Display,TEXT("BAY_TRACE tape=%d frame=%d keys=%u stage=%d ticks=%d s=%.3f x=%.3f v=%.3f gates=%d lit=%d mode=%d fault=%d"),
                    Scenario,Tape.frame-1,Tape.mask(),Run.stage+1,Run.lap.ticks,Run.car.s,Run.car.x,Run.car.v,Run.lap.passed,Run.lap.lit,int32(Run.mode),int32(Run.fault));
        }
        if(!Tape.done())return;
        const bool bMatch=Tape.matches(Game.race);
        bPassed&=bMatch;
        UE_LOG(LogHarbor,Display,TEXT("BAY_TAPE id=%d pass=%d bank=%d ticks=%d"),Scenario,int32(bMatch),Game.race.bank.ticks,Game.race.lap.ticks);
        if(++Scenario<bay::NumTapes){Game.startTape(Scenario);return;}
        bEnded=true;
        UE_LOG(LogHarbor,Display,TEXT("BAY_RESULT project=BayLight pass=%d"),int32(bPassed));
        FPlatformMisc::RequestExitWithStatus(false,bPassed?0:1);
        return;
    }
    APlayerController* Pad=GetWorld()->GetFirstPlayerController();
    if((bPilot||bTrial)&&(!Pad||!bPrepared))
    {
        if(++WaitTicks>600)
        {
            bEnded=true;
            UE_LOG(LogHarbor,Error,TEXT("BAY_DRIVE input processing did not spin up"));
            FPlatformMisc::RequestExitWithStatus(false,2);
        }
        return;
    }
    if(!Pad||(bTrial&&Remaining<=0))return;
    const unsigned Holds=unsigned(Pad->IsInputKeyDown(EKeys::W))|
        (unsigned(Pad->IsInputKeyDown(EKeys::S))<<1)|
        (unsigned(Pad->IsInputKeyDown(EKeys::A))<<2)|
        (unsigned(Pad->IsInputKeyDown(EKeys::D))<<3);
    const unsigned Edges=(unsigned(Pad->WasInputKeyJustPressed(EKeys::Enter))<<4)|
        (unsigned(Pad->WasInputKeyJustPressed(EKeys::P))<<5)|
        (unsigned(Pad->WasInputKeyJustPressed(EKeys::R))<<6)|
        (unsigned(Pad->WasInputKeyJustPressed(EKeys::T))<<7);
    Game.tick(Delta,Holds,Edges);
    if(bPilot)CheckPlayer(Holds|Edges);
    if(bTrial)ObserveTrial(Holds|Edges);
    if(!GIsEditor&&Pad->WasInputKeyJustPressed(EKeys::Escape))
        FPlatformMisc::RequestExit(false);
}

void ABayLightPlayer::PreProcessInput(const float DeltaTime,const bool bGamePaused)
{
    Super::PreProcessInput(DeltaTime,bGamePaused);
    const auto* Host=GetWorld()->GetAuthGameMode<ABayLightMode>();
    if(!Host||!Host->Driver||Host->Driver->bEnded)return;
    auto* Agent=Host->Driver.Get();
    if(!Agent->bPilot&&!Agent->bTrial)return;
    const unsigned Buttons=Agent->bTrial?Agent->TrialButtons():Agent->PrepareKeys();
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

// Only local numeric masks and frame counts are accepted. No console execution.
unsigned UBayLightDrive::TrialButtons()
{
    bPrepared=true;
    if(Remaining>0)return Expected;
    const FString File=FPaths::ProjectSavedDir()/TEXT("BayQA")/FString::Printf(TEXT("Trial-%s/Step%03d.txt"),*Attempt,StepId);
    IFileManager& Files=IFileManager::Get();
    if(!Files.FileExists(*File))
    {
        if(FPlatformTime::Seconds()-LastInputAt>150.)
        {
            bEnded=true;
            UE_LOG(LogHarbor,Error,TEXT("BAY_TRIAL timed out"));
            FPlatformMisc::RequestExitWithStatus(false,4);
        }
        FPlatformProcess::Sleep(.08f);
        return 0;
    }
    FString Text,Key,Count;
    bool Valid=Files.FileSize(*File)<=20&&FFileHelper::LoadFileToString(Text,*File)&&
        Text.TrimStartAndEnd().Split(TEXT(" "),&Key,&Count)&&Key.IsNumeric()&&Count.IsNumeric();
    const int32 Mask=FCString::Atoi(*Key);
    Requested=FCString::Atoi(*Count);
    Valid=Valid&&Mask>=0&&Mask<=127&&Requested>=0&&Requested<=1200&&StepId<=256;
    if(!Valid||Requested==0)
    {
        bEnded=true;
        const bool Ok=Valid&&StepId>1&&Mask==0;
        UE_LOG(LogHarbor,Display,TEXT("BAY_TRIAL_DONE steps=%d pass=%d"),StepId-1,int32(Ok));
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:5);
        return 0;
    }
    Remaining=Requested;
    Expected=unsigned(Mask);
    return Expected;
}

void UBayLightDrive::ObserveTrial(unsigned Observed)
{
    bPrepared=false;
    if(Remaining<=0)return;
    const unsigned Actual=Expected&(Remaining==Requested?127u:15u);
    if(Observed!=Actual||Game.demo)
    {
        bEnded=true;
        UE_LOG(LogHarbor,Error,TEXT("BAY_TRIAL mismatch expected=%u actual=%u"),Actual,Observed);
        FPlatformMisc::RequestExitWithStatus(false,6);
        return;
    }
    if(--Remaining>0)return;
    const auto& R=Game.race;
    UE_LOG(LogHarbor,Display,TEXT("BAY_TRIAL step=%d keys=%u frames=%d mode=%s fault=%d stage=%d ticks=%d metres=%.4f offset=%.4f speed=%.4f steering=%.4f passed=%d lit=%d bank=%d bonus=%d"),
        StepId,Expected,Requested,UTF8_TO_TCHAR(bay::Status(R.mode)),int32(R.fault),R.stage+1,R.lap.ticks,R.car.s,R.car.x,R.car.v,R.car.steer,R.lap.passed,R.lap.lit,R.bank.ticks,R.bonus);
    Capture(*FString::Printf(TEXT("Trial-%s/Step%03d"),*Attempt,StepId));
    ++StepId;
    Expected=0;
    LastInputAt=FPlatformTime::Seconds();
}

int32 UBayLightDrive::TapeId() const
{
    static const int32 Order[]={1,2,4,5,0,3};
    return Order[Scenario];
}

unsigned UBayLightDrive::PrepareKeys()
{
    bPrepared=true;
    if(Frame<0)return 0;
    const bay::Tape& Tape=bay::Tapes[TapeId()];
    while(Cursor+1<Tape.count&&Frame>=Tape.data[Cursor+1].frame)++Cursor;
    Expected=Tape.data[Cursor].keys;
    return Expected;
}

void UBayLightDrive::Capture(const TCHAR* Name)
{
    if(!bCapture)return;
    const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("BayQA")/(FString(Name)+TEXT(".png")));
    FScreenshotRequest::RequestScreenshot(File,false,false);
    UE_LOG(LogHarbor,Display,TEXT("BAY_SHOT %s"),Name);
}

void UBayLightDrive::CheckPlayer(unsigned Observed)
{
    bPrepared=false;
    const int32 Id=TapeId();
    const auto& Tape=bay::Tapes[Id];
    if(Frame<0)
    {
        if(Frame==-6&&Scenario==4)Capture(TEXT("Brief"));
        ++Frame;
        return;
    }
    const auto& Race=Game.race;
    const auto& Lap=Race.lap;
    const auto& Car=Race.car;
    const bool Last=Frame+1==Tape.data[Tape.count-1].frame;
    if(Observed!=Expected||Game.demo)
    {
        UE_LOG(LogHarbor,Error,TEXT("BAY_INPUT_MISMATCH id=%d frame=%d expected=%u actual=%u"),Id,Frame,Expected,Observed);
        bPassed=false;
    }
    if(Frame==0||Observed!=Sent||(Frame+1)%120==0||Last||Lap.passed!=LastGate||Race.mode!=LastMode)
    {
        UE_LOG(LogHarbor,Display,TEXT("BAY_KEY id=%d frame=%d keys=%u stage=%d ticks=%d metres=%.4f offset=%.4f speed=%.4f passed=%d lit=%d s1=%d s2=%d s3=%d s4=%d bank=%d bonus=%d mode=%s fault=%d"),
            Id,Frame,Observed,Race.stage+1,Lap.ticks,Car.s,Car.x,Car.v,Lap.passed,Lap.lit,Lap.split[0],Lap.split[1],Lap.split[2],Lap.split[3],Race.bank.ticks,Race.bonus,UTF8_TO_TCHAR(bay::Status(Race.mode)),int32(Race.fault));
    }
    LastGate=Lap.passed;LastMode=Race.mode;Sent=Observed;
    if(Id==0)
    {
        if(Frame==1579)Capture(TEXT("Gate"));
        if(Frame==6413)Capture(TEXT("Transfer"));
        if(Frame==6579)Capture(TEXT("Rain"));
        if(Last)Capture(TEXT("Victory"));
    }
    if(Id==3)
    {
        if(Frame==1)Capture(TEXT("Reverse"));
        if(Frame==1820)Capture(TEXT("Pause"));
        if(Observed&bay::Reset)Capture(TEXT("Reset"));
    }
    if(++Frame<Tape.data[Tape.count-1].frame&&bPassed)return;
    bool Match=false;
    switch(Id)
    {
        case 0:Match=Race.mode==bay::Mode::Clear&&Race.bank.ticks==6413&&Lap.ticks==6983&&Lap.lit==3&&Race.bonus==3;break;
        case 1:Match=Race.fault==bay::Fault::Accuracy&&Lap.ticks==6410&&Lap.lit==2;break;
        case 2:Match=Race.fault==bay::Fault::Slow&&Lap.ticks==8623&&Lap.lit==3;break;
        case 3:Match=Race.mode==bay::Mode::Run&&Race.stage==0&&Lap.ticks==120&&Lap.lit==0&&Race.bank.ticks==0;break;
        case 4:Match=Race.fault==bay::Fault::Miss&&Lap.passed==0;break;
        case 5:Match=Race.fault==bay::Fault::Barrier&&Lap.passed==0;break;
    }
    bPassed&=Match;
    UE_LOG(LogHarbor,Display,TEXT("BAY_DRIVE_END id=%d pass=%d"),Id,int32(bPassed));
    if(bPassed&&++Scenario<bay::NumTapes){Frame=-12;Cursor=0;Sent=0;Expected=0;return;}
    bEnded=true;
    UE_LOG(LogHarbor,Display,TEXT("BAY_DRIVE_DONE pass=%d"),int32(bPassed));
    FPlatformMisc::RequestExitWithStatus(false,bPassed?0:1);
}

void ABayLightHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Mode=GetWorld()->GetAuthGameMode<ABayLightMode>();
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

UBayLightMakeCommandlet::UBayLightMakeCommandlet()
{
    IsClient=false; IsServer=false; IsEditor=true; LogToConsole=true;
}

int32 UBayLightMakeCommandlet::Main(const FString& Params)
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
        auto* Spec=NewObject<UBayLightPreset>(Package,TEXT("Course"),RF_Public|RF_Standalone);
        if(!Save(Package,Spec,AssetFile))return 3;
    }
    for(const TCHAR* MapName:{TEXT("Breakwater"),TEXT("TimingLab")})
    {
        const FString MapFile=Folder/(FString(MapName)+TEXT(".umap"));
        if(IFileManager::Get().FileExists(*MapFile))continue;
        UPackage* Package=CreatePackage(*(FString(TEXT("/Game/Harbor/"))+MapName));
        UWorld* LevelWorld=UWorld::CreateWorld(EWorldType::Editor,false,FName(MapName),Package);
        if(!LevelWorld)return 4;
        LevelWorld->SetFlags(RF_Public|RF_Standalone);
        LevelWorld->GetWorldSettings()->DefaultGameMode=ABayLightMode::StaticClass();
        APlayerStart* Start=LevelWorld->SpawnActor<APlayerStart>(FVector(0,0,100),FRotator::ZeroRotator);
        const bool bSaved=Start&&Save(Package,LevelWorld,MapFile);
        LevelWorld->DestroyWorld(false);
        if(!bSaved)return 5;
    }
    UE_LOG(LogHarbor,Display,TEXT("BAY_ASSETS_READY BayLight"));
    return 0;
#else
    return 1;
#endif
}
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Sim/Cases.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBayRuleSpec,"BayLight.Rules",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FBayRuleSpec::RunTest(const FString& Parameters)
{
    bool bOK=true;
    bay::Cases([&](const char* Label,bool bSuccess)
    {
        TestTrue(FString(UTF8_TO_TCHAR(Label)),bSuccess);
        bOK&=bSuccess;
    });
    return bOK;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBayTapeSpec,"BayLight.Tapes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FBayTapeSpec::RunTest(const FString& Parameters)
{
    bool bOK=true;
    for(int32 I=0;I<bay::NumTapes;++I)
    {
        bay::Race Run;
        bay::Replay Playback;
        Playback.id=I;
        while(!Playback.done())Playback.next(Run);
        const bool bMatch=Playback.matches(Run);
        TestTrue(FString(UTF8_TO_TCHAR(bay::Tapes[I].label)),bMatch);
        bOK&=bMatch;
    }
    return bOK;
}
#endif
