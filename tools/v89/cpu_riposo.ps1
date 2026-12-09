# voce 89: CPU del solo nbmodes.exe a riposo (test-mode, rig di prova), media su una finestra di secondi
param ([Parameter(Mandatory)] [string] $DirList, [int] $Warmup = 20, [int] $Seconds = 15, [string] $Rig = 'laytest-v89', [switch] $Gui)
$B = 'C:\Users\IC8TEM\Documents\NBMODES-build'
$env:PATH = "$B\hamlib-prefix\bin;$B\fftw-prefix\bin;C:\msys64\ucrt64\bin;" + $env:PATH
if ($Gui) { $env:NBM_TEST_GUI = '1' }
foreach ($E in ($DirList -split ";")) {
  $p = Start-Process "$E\nbmodes.exe" -ArgumentList '--test-mode', "--rig-name=$Rig" -WorkingDirectory $E -PassThru
  Start-Sleep $Warmup; $p.Refresh(); $c0 = $p.TotalProcessorTime.TotalSeconds
  Start-Sleep $Seconds; $p.Refresh(); $c1 = $p.TotalProcessorTime.TotalSeconds
  $kids = @(Get-CimInstance Win32_Process -Filter "ParentProcessId=$($p.Id)" | ForEach-Object ProcessId)
  Stop-Process -Id $p.Id -Force; foreach ($k in $kids) { Stop-Process -Id $k -Force -ErrorAction SilentlyContinue }
  '{0,-70} {1,6:N1} % di un core' -f $E, (100 * ($c1 - $c0) / $Seconds)
  Start-Sleep 2
}
