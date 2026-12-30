param(
    [ValidateSet('Build','Compile','Maps','Batch','Automation','Pilot','Live','Trial','Play','All')][string]$Action='Play',
    [string]$UE='F:\Epic\UE_5.6'
)
$ErrorActionPreference='Stop'
$Project='BayLight'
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
    foreach($Item in @('Course.uasset','Breakwater.umap','TimingLab.umap')){
        $Asset=Get-Item -LiteralPath (Join-Path $PSScriptRoot "Content\Harbor\$Item")
        if($Asset.Length -lt 32){throw "Empty $Item"}
    }
}
if($Action -in 'Batch','All'){
    Invoke-HarborEditor 'Race' @('/Game/Harbor/TimingLab','-game','-BayBatch','-UseFixedTimeStep','-FPS=60') "BAY_RESULT project=$Project pass=1"
    foreach($Id in 0..5){
        if(!(Select-String -LiteralPath "$Logs\Race.log" -SimpleMatch "BAY_TAPE id=$Id pass=1" -Quiet)){throw "Missing tape $Id"}
    }
}
if($Action -in 'Automation','All'){
    $BatchFlags=$Common+@('-NullRHI')
    $Report=Join-Path $Logs ("Report-"+[Guid]::NewGuid().ToString('N'))
    Invoke-HarborEditor 'Automation' @('-ExecCmds=Automation RunTests BayLight.','-TestExit=Automation Test Queue Empty',"-ReportExportPath=$Report") 'Automation Test Queue Empty'
    $Summary=Get-Content -LiteralPath "$Report\index.json" -Raw -Encoding utf8 | ConvertFrom-Json
    foreach($Name in 'BayLight.Rules','BayLight.Tapes'){
        $Found=@($Summary.tests|Where-Object { $_.fullTestPath -eq $Name -and $_.state -eq 'Success' })
        if($Found.Count -ne 1){throw "Unconfirmed test $Name"}
    }
    if($Summary.failed -ne 0){throw "Automation failed"}
}
if($Action -in 'Pilot','Live'){
    $Params=@('/Game/Harbor/Breakwater','-game','-BayPilot','-UseFixedTimeStep','-FPS=120','-NoPause','-NoAudio')
    if($Action -eq 'Live'){
        $BatchFlags=$Common+@('-RenderOffScreen','-windowed','-ResX=960','-ResY=540','-ForceRes','-BayCapture','-d3d11','-NoMouseCapture')
    }
    $StartTime=[datetime]::UtcNow
    Invoke-HarborEditor $Action $Params 'BAY_DRIVE_DONE pass=1'
    $Required=if($Action -eq 'Live'){@(0,3)}else{0..5}
    foreach($Id in $Required){
        if(!(Select-String -LiteralPath "$Logs\$Action.log" -SimpleMatch "BAY_DRIVE_END id=$Id pass=1" -Quiet)){throw "Missing keyboard tape $Id"}
    }
    if($Action -eq 'Live'){
        foreach($Shot in 'Brief','Gate','Transfer','Rain','Victory','Reverse','Pause','Reset'){
            $Image=Get-Item -LiteralPath "$Logs\$Shot.png"
            if($Image.LastWriteTimeUtc -lt $StartTime -or $Image.Length -lt 1000){throw "Old or empty screenshot $Shot"}
        }
    }
}
if($Action -eq 'Trial'){
    $Tag=[Guid]::NewGuid().ToString('N')
    $Scratch=Join-Path $Logs ("Trial-"+$Tag)
    [void][IO.Directory]::CreateDirectory($Scratch)
    $BatchFlags=$Common+@('-RenderOffScreen','-windowed','-ResX=960','-ResY=540','-ForceRes','-d3d11','-NoMouseCapture')
    Invoke-HarborEditor 'Trial' @('/Game/Harbor/Breakwater','-game',"-BayAttempt=$Tag",'-UseFixedTimeStep','-FPS=120','-NoPause','-NoAudio') 'BAY_TRIAL_DONE steps='
    if(!(Select-String -LiteralPath "$Logs\Trial.log" -SimpleMatch 'pass=1' -Quiet)){throw 'Trial did not close cleanly'}
}
if($Action -eq 'Play'){
    if(!(Test-Path -LiteralPath "$PSScriptRoot\Content\Harbor\Breakwater.umap")){throw 'Run Build and Maps before Play'}
    & $Game $File '/Game/Harbor/Breakwater' -game -windowed -ResX=1280 -ResY=720 -NoSplash -NoLiveCoding -NoSound -NoAnalytics -NoMouseCapture -d3d11 -cores=2 -NoShaderWorker -ddc=InstalledNoZenLocalFallback '-ini:EditorSettings:[/Script/UnrealEd.AnalyticsPrivacySettings]:bSendUsageData=False' | Out-Null
    if($LASTEXITCODE -ne 0){throw "Game returned $LASTEXITCODE"}
}
