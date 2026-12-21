# Periodic capture of an area of the screen to PNG (to compare the original with the SDL build frame by frame).
# Saves only when the image changes (hash of the pixels). Usage:
#   pwsh -File tools/debug/screen_grab.ps1 -Out build/grab/sdl -Seconds 120 -Interval 100 -X 0 -Y 1200 -W 1400 -H 240
param(
    [Parameter(Mandatory = $true)][string]$Out,
    [int]$Seconds = 60,
    [int]$Interval = 100,
    [int]$X = 0, [int]$Y = 0, [int]$W = 0, [int]$H = 0
)
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type @'
using System.Runtime.InteropServices;
public static class Dpi { [DllImport("user32.dll")] public static extern bool SetProcessDPIAware(); }
'@
[Dpi]::SetProcessDPIAware() | Out-Null
$screen = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
if ($W -le 0) { $W = $screen.Width - $X }
if ($H -le 0) { $H = $screen.Height - $Y }
New-Item -ItemType Directory -Force $Out | Out-Null
$bmp = New-Object System.Drawing.Bitmap $W, $H
$g = [System.Drawing.Graphics]::FromImage($bmp)
$md5 = [System.Security.Cryptography.MD5]::Create()
$last = ''
$n = 0
$t0 = [DateTime]::Now
"screen {0}x{1}, area {2},{3} {4}x{5}" -f $screen.Width, $screen.Height, $X, $Y, $W, $H
while (([DateTime]::Now - $t0).TotalSeconds -lt $Seconds) {
    try {
        $g.CopyFromScreen($X, $Y, 0, 0, $bmp.Size)
        $ms = New-Object System.IO.MemoryStream
        $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Bmp)
        $hash = [BitConverter]::ToString($md5.ComputeHash($ms.ToArray()))
        if ($hash -ne $last) {
            $last = $hash
            $ms2 = [System.IO.File]::Create((Join-Path $Out ('grab_{0:D5}_{1:D6}.png' -f $n, [int](([DateTime]::Now - $t0).TotalMilliseconds))))
            $bmp.Save($ms2, [System.Drawing.Imaging.ImageFormat]::Png)
            $ms2.Close()
            $n++
        }
        $ms.Dispose()
    } catch { Write-Host ("erro: " + $_.Exception.Message) }
    Start-Sleep -Milliseconds $Interval
}
"{0} imagens em {1}" -f $n, $Out
