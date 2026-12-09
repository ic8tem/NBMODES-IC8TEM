# voce 89: avvia nbmodes (test-mode) e fotografa la finestra principale dopo N secondi (PrintWindow)
param ([Parameter(Mandatory)] [string] $Exe, [Parameter(Mandatory)] [string] $Png, [int] $Wait = 25, [string] $Rig = 'laytest-v89')
$B = 'C:\Users\IC8TEM\Documents\NBMODES-build'
$env:PATH = "$B\hamlib-prefix\bin;$B\fftw-prefix\bin;C:\msys64\ucrt64\bin;" + $env:PATH
$env:NBM_TEST_GUI = '1'
Add-Type -AssemblyName System.Drawing
Add-Type -Namespace V89 -Name F -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool PrintWindow(System.IntPtr h, System.IntPtr dc, uint f);
[DllImport("user32.dll")] public static extern bool GetWindowRect(System.IntPtr h, out RECT r);
public struct RECT { public int L, T, R, B; }
'@
$p = Start-Process "$Exe\nbmodes.exe" -ArgumentList '--test-mode', "--rig-name=$Rig" -WorkingDirectory $Exe -PassThru
Start-Sleep $Wait; $p.Refresh()
$h = $p.MainWindowHandle; $r = New-Object V89.F+RECT; [void][V89.F]::GetWindowRect($h, [ref]$r)
$bmp = New-Object System.Drawing.Bitmap ([math]::Max(1, $r.R - $r.L)), ([math]::Max(1, $r.B - $r.T))
$g = [System.Drawing.Graphics]::FromImage($bmp); $dc = $g.GetHdc(); [void][V89.F]::PrintWindow($h, $dc, 2); $g.ReleaseHdc($dc); $g.Dispose()
$bmp.Save($Png); $bmp.Dispose()
$kids = @(Get-CimInstance Win32_Process -Filter "ParentProcessId=$($p.Id)" | ForEach-Object ProcessId)
Stop-Process -Id $p.Id -Force; foreach ($k in $kids) { Stop-Process -Id $k -Force -ErrorAction SilentlyContinue }
"$Png  $($r.R - $r.L)x$($r.B - $r.T)"
