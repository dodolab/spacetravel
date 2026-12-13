param([string]$Executable = '.\voyage-gui.exe')
$ErrorActionPreference = 'Stop'
Push-Location "$PSScriptRoot\.."
try {
    $gui = (Resolve-Path $Executable).Path
    $shots = Join-Path (Get-Location) 'validation\gui'
    $common = '--scene 3 --phase 0.26 --samples 3 --width 1280 --height 720'
    .\Voyage.exe --scene 3 --phase 0.26 --samples 3 --width 1280 --height 720 --capture "$shots\baseline.png"
    if ($LASTEXITCODE) { throw 'Baseline capture failed' }
    # Working directory deliberately has no shader tree.
    foreach ($mode in 'clean','flight','keys') {
        $arguments = "$common --capture `"$shots\$mode.png`""
        if ($mode -ne 'clean') { $arguments += " --preview-ui $mode" }
        $process = Start-Process -FilePath $gui -WorkingDirectory $shots -ArgumentList $arguments -PassThru -Wait
        if ($process.ExitCode) { throw "GUI capture failed: $mode" }
    }
    $hashes = foreach ($name in 'baseline','clean','flight','keys') {
        (Get-FileHash "$shots\$name.png").Hash
    }
    if ($hashes[0] -ne $hashes[1]) { throw 'GUI changed the clean capture' }
    if (($hashes | Sort-Object -Unique).Count -ne 3) { throw 'Missing or duplicate panel' }
    Write-Host 'Both panels rendered; clean capture identical to HUD-free build.'
} finally {
    Pop-Location
}
