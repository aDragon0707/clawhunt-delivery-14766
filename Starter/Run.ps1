param(
    [ValidateSet('Build','Compile','Maps','Batch','Automation','Pilot','Live','Play','All')][string]$Action='Play',
    [string]$UE='F:\Epic\UE_5.6'
)
$ErrorActionPreference='Stop'
$Project='BayLab'
$File=Join-Path $PSScriptRoot "$Project.uproject"
$Engine=Join-Path $UE 'Engine'
$Version=Get-Content -LiteralPath (Join-Path $Engine 'Build\Build.version') -Raw -Encoding utf8 | ConvertFrom-Json
if("$($Version.MajorVersion).$($Version.MinorVersion).$($Version.PatchVersion)" -ne '5.6.1'){throw 'Expected UE 5.6.1'}
$Build=Join-Path $Engine 'Build\BatchFiles\Build.bat'
$Cmd=Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
$Game=Join-Path $Engine 'Binaries\Win64\UnrealEditor.exe'
$Logs=Join-Path $PSScriptRoot 'Saved\BayQA'
[void][IO.Directory]::CreateDirectory($Logs)
$Common=@('-ini:EditorSettings:[/Script/UnrealEd.AnalyticsPrivacySettings]:bSendUsageData=False','-ddc=InstalledNoZenLocalFallback','-NoSplash','-Unattended','-NoSound','-NoP4','-NoLiveCoding','-NoAnalytics','-NoCrashDialog','-NoXGE','-stdout','-FullStdOutLogOutput','-NoVSync','-NoTextureStreaming','-NoLoadingScreen','-cores=2','-NoShaderWorker','-NoScreenMessages','-NoAutoSave','-NoSteam','-NoEOS','-NoZenLoader','-NoAsyncLoadingThread')
$BatchFlags=$Common+@('-NullRHI','-NoShaderCompile')
function Invoke-HarborEditor([string]$Phase,[string[]]$Arguments,[string]$Marker){
    $Log=Join-Path $Logs "$Phase.log"
    & $Cmd $File @Arguments @BatchFlags "-abslog=$Log"
    if($LASTEXITCODE -ne 0){throw "$Phase failed with exit $LASTEXITCODE"}
    if(!(Select-String -LiteralPath $Log -SimpleMatch $Marker -Quiet)){throw "Missing $Marker in $Log"}
}
if($Action -eq 'Compile'){
    & $Build $Project Win64 Development "-Project=$File" '-NoLink' '-MaxParallelActions=1' '-NoXGE' '-NoUBA' '-NoUBALocal' '-NoFASTBuild' '-NoSNDBS' '-NoHotReloadFromIDE' "-Log=$Logs\Compile.log"
    if($LASTEXITCODE -ne 0){throw "Game compile failed with exit $LASTEXITCODE"}
}
if($Action -in 'Build','All'){
    & $Build "${Project}Editor" Win64 Development "-Project=$File" '-MaxParallelActions=1' '-NoXGE' '-NoUBA' '-NoUBALocal' '-NoFASTBuild' '-NoSNDBS' '-NoHotReloadFromIDE' "-Log=$Logs\Build.log"
    if($LASTEXITCODE -ne 0){throw "Build failed with exit $LASTEXITCODE"}
    if(!(Test-Path -LiteralPath "$PSScriptRoot\Binaries\Win64\UnrealEditor-$Project.dll")){throw "Editor module absent"}
}
if($Action -in 'Maps','All'){
    Invoke-HarborEditor 'Make' @("-run=${Project}Make") "BAY_ASSETS_READY $Project"
    foreach($Item in @('Course.uasset','Survey.umap')){
        $Asset=Get-Item -LiteralPath (Join-Path $PSScriptRoot "Content\Harbor\$Item")
        if($Asset.Length -lt 32){throw "Empty $Item"}
    }
}
if($Action -in 'Batch','All'){
    Invoke-HarborEditor 'Race' @('/Game/Harbor/Survey','-game','-BayBatch','-UseFixedTimeStep','-FPS=60') "BAY_RESULT project=$Project pass=1"
    
}
if($Action -eq 'Automation'){throw 'Run Automation from the Reference project'}
if($Action -in 'Pilot','Live'){
    if($Action -eq 'Live'){
        $BatchFlags=$Common+@('-RenderOffScreen','-windowed','-ResX=960','-ResY=540','-ForceRes','-BayCapture','-d3d11','-NoMouseCapture')
    }
    $StartTime=[datetime]::UtcNow
    Invoke-HarborEditor $Action @('/Game/Harbor/Survey','-game','-BayTour','-UseFixedTimeStep','-FPS=120','-NoPause') 'BAY_TOUR_DONE pass=1'
    if($Action -eq 'Live'){
        foreach($Shot in 'Survey16','Survey54','Survey70'){
            $Image=Get-Item -LiteralPath "$Logs\$Shot.png"
            if($Image.LastWriteTimeUtc -lt $StartTime -or $Image.Length -lt 1000){throw "Old or empty screenshot $Shot"}
        }
    }
}
if($Action -eq 'Play'){
    if(!(Test-Path -LiteralPath "$PSScriptRoot\Content\Harbor\Survey.umap")){throw 'Run Build and Maps before Play'}
    & $Game $File '/Game/Harbor/Survey' -game -windowed -ResX=1280 -ResY=720 -NoSplash -NoLiveCoding -NoSound -NoAnalytics -NoMouseCapture -d3d11 -cores=2 -NoShaderWorker -ddc=InstalledNoZenLocalFallback '-ini:EditorSettings:[/Script/UnrealEd.AnalyticsPrivacySettings]:bSendUsageData=False' | Out-Null
    if($LASTEXITCODE -ne 0){throw "Game returned $LASTEXITCODE"}
}
