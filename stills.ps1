$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $shots = @(
        @{scene=1; phase='0.5133333333333333'; name='photosphere'},
        @{scene=1; phase='0.756'; name='departure'},
        @{scene=2; phase='0.53'; name='cavity'},
        @{scene=3; phase='0.31'; name='spiral'},
        @{scene=3; phase='0.86'; name='crossing'},
        @{scene=4; phase='0.57'; name='shadow'},
        @{scene=5; phase='0.29'; name='drift'}
    )
    foreach ($shot in $shots) {
        .\Voyage.exe --scene $shot.scene --phase $shot.phase --quality 2 --samples 24 --capture "stills/$($shot.name).png"
        if ($LASTEXITCODE) { throw "Render failed: $($shot.name)" }
    }
} finally {
    Pop-Location
}
