param([string]$VS='')
$ErrorActionPreference='Stop'
Push-Location -LiteralPath (Split-Path -Path $PSScriptRoot -Parent)
try {
    if($VS){ & .\Tests\RunLocal.cmd $VS }else{ & .\Tests\RunLocal.cmd }
    if($LASTEXITCODE){throw 'Independent C++ tests failed'}
    if($VS){ & .\Tests\SourceFrames.cmd $VS }else{ & .\Tests\SourceFrames.cmd }
    if($LASTEXITCODE){throw 'Frame generation failed'}
    Add-Type -AssemblyName System.Drawing
    function Get-BayRasterDigest([string]$Path){
        $bmp=[System.Drawing.Bitmap]::new((Resolve-Path -LiteralPath $Path).Path)
        try {
            if($bmp.Width -ne 960 -or $bmp.Height -ne 540){throw "Unexpected size $Path"}
            $area=[System.Drawing.Rectangle]::new(0,0,960,540)
            $bits=$bmp.LockBits($area,[System.Drawing.Imaging.ImageLockMode]::ReadOnly,[System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
            try {
                $buffer=[byte[]]::new(960*540*4)
                for($y=0;$y -lt 540;$y++){
                    [Runtime.InteropServices.Marshal]::Copy([IntPtr]::Add($bits.Scan0,$y*$bits.Stride),$buffer,$y*3840,3840)
                }
                return [Convert]::ToHexString([System.Security.Cryptography.SHA256]::HashData($buffer))
            } finally { $bmp.UnlockBits($bits) }
        } finally { $bmp.Dispose() }
    }
    $rows=@(foreach($file in (Get-ChildItem -LiteralPath 'Evidence' -Recurse -Filter '*.png' -File | Sort-Object FullName)){
        $name=$file.BaseName
        $observed=Get-BayRasterDigest $file.FullName
        if($file.Directory.Name -eq 'UE'){
            $raw=Get-Item -LiteralPath "Local\Art\$name.bgra"
            if($raw.Length -ne 2073600){throw "Unexpected raw size $name"}
            $expected=(Get-FileHash -LiteralPath $raw.FullName -Algorithm SHA256).Hash
            $label="Evidence/UE/$name.png"
        }else{
            $expected=Get-BayRasterDigest "Local\Frames\$name.bmp"
            $label="Evidence/$name.png"
        }
        [PSCustomObject]@{path=$label;replayed_bgra=$expected;supplied_bgra=$observed;equal=($expected -eq $observed)}
    })
    $rows | Export-Csv -LiteralPath Local/Artwork.csv -Encoding utf8NoBOM
    $failed=@($rows | Where-Object { !$_.equal })
    if($rows.Count -ne 28 -or $failed.Count){
        $failed | ForEach-Object {Write-Output ('DIFF '+$_.path)}
        throw ('Unexpected evidence or mismatch. Files='+$rows.Count+' mismatched='+$failed.Count)
    }
    Write-Output 'PASS 28/28 independent pixel matches at 960x540 BGRA (10 offline, 18 game viewport)'
}finally{Pop-Location}
