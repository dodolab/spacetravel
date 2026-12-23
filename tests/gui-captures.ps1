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
        $process = Start-Process -FilePath $gui -WorkingDirectory $shots -ArgumentList $arguments -WindowStyle Hidden -PassThru -Wait
        if ($process.ExitCode) { throw "GUI capture failed: $mode" }
    }
    $hashes = foreach ($name in 'baseline','clean','flight','keys') {
        (Get-FileHash "$shots\$name.png").Hash
    }
    if ($hashes[0] -ne $hashes[1]) { throw 'GUI changed the clean capture' }
    if (($hashes | Sort-Object -Unique).Count -ne 3) { throw 'Missing or duplicate panel' }
    Write-Host 'Both panels rendered; clean capture identical to HUD-free build.'
    # Check the embedded lens shader and its cinematic post-processing too.
    foreach ($phase in '0','0.25','0.75') {
        $file = "$shots\hole-$phase.png"
        $embedded = "$shots\hole-embedded-$phase.png"
        .\Voyage.exe --scene 4 --phase $phase --samples 3 --width 640 --height 360 --capture $file
        if ($LASTEXITCODE) { throw 'Black-hole baseline capture failed' }
        $arguments = "--scene 4 --phase $phase --samples 3 --width 640 --height 360 --capture `"$embedded`""
        $process = Start-Process -FilePath $gui -WorkingDirectory $shots -ArgumentList $arguments -WindowStyle Hidden -PassThru -Wait
        if ($process.ExitCode) { throw 'Embedded black-hole capture failed' }
        if ((Get-FileHash $file).Hash -ne (Get-FileHash $embedded).Hash) { throw 'Black-hole GUI render differs' }
    }
    Write-Host 'Black-hole wide view and both close approaches match the standalone GUI.'
    foreach ($phase in '0','0.0087534618','0.022915585612','0.221265356035','0.911956573771','1') {
        $file = "$shots\light-$phase.png"
        $embedded = "$shots\light-embedded-$phase.png"
        .\Voyage.exe --light-speed --phase $phase --samples 3 --width 640 --height 360 --capture $file
        if ($LASTEXITCODE) { throw 'Light-speed baseline capture failed' }
        $arguments = "--light-speed --phase $phase --samples 3 --width 640 --height 360 --capture `"$embedded`""
        $process = Start-Process -FilePath $gui -WorkingDirectory $shots -ArgumentList $arguments -WindowStyle Hidden -PassThru -Wait
        if ($process.ExitCode) { throw 'Embedded light-speed capture failed' }
        if ((Get-FileHash $file).Hash -ne (Get-FileHash $embedded).Hash) { throw 'Light-speed GUI render differs' }
    }
    Write-Host 'Light-speed departure, Mercury, Earth, Saturn and Pluto match the standalone GUI.'
    # A transfer endpoint, its next start and the embedded render must agree.
    foreach ($shot in 'Jupiter','Io') {
        $phase = if ($shot -eq 'Io') { '0' } else { '1' }
        .\Voyage.exe --body $shot --phase $phase --width 640 --height 360 --samples 2 --capture "$shots\$shot.png"
        if ($LASTEXITCODE) { throw "Solar shot failed: $shot" }
    }
    $arguments = "--body io --width 640 --height 360 --samples 2 --capture `"$shots\embedded.png`""
    $process = Start-Process -FilePath $gui -WorkingDirectory $shots -ArgumentList $arguments -WindowStyle Hidden -PassThru -Wait
    if ($process.ExitCode) { throw 'Embedded Solar System capture failed' }
    $hashes = foreach ($name in 'Jupiter','Io','embedded') {
        (Get-FileHash "$shots\$name.png").Hash
    }
    if (($hashes | Sort-Object -Unique).Count -ne 1) { throw 'Mismatch at Jupiter / Io boundary or embedded map' }
    Write-Host 'Jupiter departure matches Io arrival and standalone GUI.'
} finally {
    Pop-Location
}
