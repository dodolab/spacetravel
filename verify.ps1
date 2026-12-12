# Exercise the real driver and PNG encoder, without needing to automate a desktop.
param([string]$Executable = '.\Voyage.exe')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    Add-Type -AssemblyName System.Drawing
    function Render([string]$name, [int]$id, [int]$seed, [int]$morph, [string]$phase = '0.42') {
        $file = "validation/check/$name.png"
        & $Executable --capture $file --width 480 --height 270 --quality 1 --samples 3 `
            --scene $id --phase $phase --seed $seed --morph $morph | Out-Host
        if ($LASTEXITCODE) { throw "Failed to render $name" }
        $image = [System.Drawing.Bitmap]::FromFile((Resolve-Path $file).Path)
        try {
            if ($image.Width -ne 480 -or $image.Height -ne 270) { throw "Bad dimensions: $name" }
            $dark = 765
            $bright = 0
            for ($y = 0; $y -lt 270; $y += 3) {
                for ($x = 0; $x -lt 480; $x += 3) {
                    $pixel = $image.GetPixel($x, $y)
                    $value = [int]$pixel.R + [int]$pixel.G + [int]$pixel.B
                    $bright = [Math]::Max($bright, $value)
                    $dark = [Math]::Min($dark, $value)
                }
            }
            if ($bright - $dark -lt 50) { throw "Low or missing signal: $name" }
        } finally {
            $image.Dispose()
        }
        return (Get-FileHash $file).Hash
    }
    $images = foreach ($scene in 1..5) { Render "scene$scene" $scene 31 0 }
    if (($images | Sort-Object -Unique).Count -ne 5) { throw 'Duplicate scenes' }
    if ((Render 'repeat' 2 31 0) -ne $images[1]) { throw 'Repeatability failure' }
    if ((Render 'alternate' 2 777 0) -eq $images[1]) { throw 'Seed ignored' }
    $departure = Render 'departure' 1 31 0 '1'
    $entry = Render 'entry' 2 31 0 '0'
    if ($departure -ne $entry) { throw 'Star departure and nebula entry do not match' }
    $cloudExit = Render 'cloudExit' 2 31 0 '1'
    $diskEntry = Render 'diskEntry' 3 31 0 '0'
    if ($cloudExit -ne $diskEntry) { throw 'Nebula departure and galaxy entry do not match' }
    $ascent = foreach ($phase in '0.70','0.76','0.83','0.91') {
        Render "ascent$phase" 2 31 0 $phase
    }
    if (($ascent | Sort-Object -Unique).Count -ne 4) { throw 'Static ascent frames' }
    if ((Render 'ascentMorph' 2 31 1 '0.83') -eq $ascent[2]) { throw 'Galaxy missing on departure' }
    foreach ($phase in '0.72','0.76','0.80','0.90') {
        if ((Render "pullback$phase" 1 31 0 $phase) -eq $entry) { throw "Static departure at $phase" }
    }
    foreach ($kind in 1..3) {
        if ((Render "morph$kind" 3 31 $kind) -eq $images[2]) { throw "Morphology $kind ignored" }
    }
    Write-Host 'GPU smoke checks passed.'
} finally {
    Pop-Location
}
