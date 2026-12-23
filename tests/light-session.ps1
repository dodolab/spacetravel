param([string]$Executable = '.\voyage-gui.exe')
$ErrorActionPreference = 'Stop'
Push-Location "$PSScriptRoot\.."
try {
    $application = (Resolve-Path $Executable).Path
    $session = Join-Path (Get-Location) ("out\light-session-{0}-{1}" -f $PID,[DateTime]::UtcNow.Ticks)
    New-Item -ItemType Directory -Path $session | Out-Null
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class VoyageSessionWindow {
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left,Top,Right,Bottom; }
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr window,int command);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr window,uint message,IntPtr w,IntPtr l);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr window,out Rect rect);
    public delegate bool WindowVisitor(IntPtr window,IntPtr parameter);
    [DllImport("user32.dll")] static extern bool EnumWindows(WindowVisitor visitor,IntPtr parameter);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out uint process);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr GetProp(IntPtr window,string property);
    public static IntPtr FindReady(uint process) {
        IntPtr found=IntPtr.Zero;
        EnumWindows((window,parameter)=>{
            uint owner;GetWindowThreadProcessId(window,out owner);
            if(owner==process && GetProp(window,"Voyage.Ready")!=IntPtr.Zero){found=window;return false;}
            return true;
        },IntPtr.Zero);
        return found;
    }
}
'@
    function Open-Flight([bool]$restart) {
        $arguments = '--light-speed --window --width 640 --height 360'
        if ($restart) { $arguments += ' --restart' }
        $process = Start-Process -FilePath $application -WorkingDirectory $session -ArgumentList $arguments -WindowStyle Hidden -PassThru
        for ($attempt=0; $attempt -lt 200; $attempt++) {
            $process.Refresh()
            if ($process.HasExited) { throw 'Light-speed application exited before opening' }
            $handle = [VoyageSessionWindow]::FindReady([uint32]$process.Id)
            if ($handle -ne [IntPtr]::Zero) {
                $process | Add-Member -NotePropertyName VoyageHandle -NotePropertyValue $handle
                return $process
            }
            Start-Sleep -Milliseconds 50
        }
        Stop-Process -Id $process.Id
        throw 'Light-speed window did not appear'
    }
    function Close-Flight($process) {
        [void][VoyageSessionWindow]::PostMessage($process.VoyageHandle,0x0010,[IntPtr]::Zero,[IntPtr]::Zero)
        if (-not $process.WaitForExit(5000)) { Stop-Process -Id $process.Id; throw 'Flight did not close' }
        if ($process.ExitCode) { throw 'Flight exited with an error' }
    }
    function Progress-Seconds {
        $file = Join-Path $session 'out\light-flight.state'
        return [double]::Parse((Get-Content -LiteralPath $file -Raw),[Globalization.CultureInfo]::InvariantCulture)*21600
    }
    $process = Open-Flight $true
    $watch = [Diagnostics.Stopwatch]::StartNew()
    Start-Sleep -Milliseconds 250
    [void][VoyageSessionWindow]::ShowWindow($process.VoyageHandle,6)
    Start-Sleep -Milliseconds 1500
    Close-Flight $process
    $watch.Stop()
    $first = Progress-Seconds
    if ($first -lt 1.3 -or [Math]::Abs($first-$watch.Elapsed.TotalSeconds) -gt .5) {
        throw "Minimized flight clock lost wall time: $first vs $($watch.Elapsed.TotalSeconds) seconds"
    }
    $process = Open-Flight $false
    $watch.Restart()
    Start-Sleep -Milliseconds 300
    # Click only this application's Pause button; do not inject global input.
    $rect = [VoyageSessionWindow+Rect]::new()
    [void][VoyageSessionWindow]::GetClientRect($process.VoyageHandle,[ref]$rect)
    $width = $rect.Right-$rect.Left; $height = $rect.Bottom-$rect.Top
    $scale = [Math]::Min(($width-8)/328,($height-8)/620)
    $margin = [Math]::Max(0,[int][Math]::Min(16*$scale,[Math]::Min(($width-328*$scale)/2,($height-620*$scale)/2)))
    $x = $margin+[int](63*$scale); $y = $margin+[int](358*$scale)
    $point = [IntPtr](($y -shl 16) -bor $x)
    [void][VoyageSessionWindow]::PostMessage($process.VoyageHandle,0x0201,[IntPtr]1,$point)
    [void][VoyageSessionWindow]::PostMessage($process.VoyageHandle,0x0202,[IntPtr]::Zero,$point)
    Start-Sleep -Milliseconds 1200
    Close-Flight $process
    $watch.Stop()
    $second = Progress-Seconds
    $active = $second-$first
    if ($active -lt .1 -or $active -gt $watch.Elapsed.TotalSeconds*.7) {
        throw "Resume/pause failed: checkpoint advanced $active seconds during $($watch.Elapsed.TotalSeconds) seconds"
    }
    Write-Host ('Session checks passed: minimized clock {0:F2}s, resumed active time {1:F2}s, paused time excluded.' -f $first,$active)
} finally {
    if ($process -and -not $process.HasExited) { Stop-Process -Id $process.Id }
    Pop-Location
}
