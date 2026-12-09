# voce 89: CPU, tempo, picco di RAM e thread di nbmodes-decoder per file WAV (riga di comando, solo lettura dei WAV)
# Uso: pwsh misura_decoder.ps1 -Bin <cartella con nbmodes-decoder.exe> -Wavs <cartella> -Args "-8 -p 15 -d 3" -N 10
param ([Parameter(Mandatory)] [string] $Bin, [Parameter(Mandatory)] [string] $Wavs, [Parameter(Mandatory)] [string] $DecArgs,
       [int] $N = 10, [string] $Tag = '')
$env:PATH = "C:\Users\IC8TEM\Documents\NBMODES-build\fftw-prefix\bin;C:\msys64\ucrt64\bin;" + $env:PATH
$tmp = Join-Path ([IO.Path]::GetTempPath()) ("v89dec-" + [guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory $tmp | Out-Null
$files = Get-ChildItem (Join-Path $Wavs '*.wav') | Sort-Object Name | Select-Object -First $N
$rows = foreach ($f in $files) {
  $p = Start-Process (Join-Path $Bin 'nbmodes-decoder.exe') -ArgumentList "$DecArgs -q -a `"$tmp`" -t `"$tmp`" `"$($f.FullName)`"" `
       -WorkingDirectory $tmp -NoNewWindow -PassThru -RedirectStandardOutput (Join-Path $tmp 'out.txt')
  $h = $p.Handle; $peakT = 0; $peakPriv = 0
  while (-not $p.HasExited) { try { $p.Refresh(); $peakT = [math]::Max($peakT, $p.Threads.Count); $peakPriv = [math]::Max($peakPriv, $p.PrivateMemorySize64) } catch {}; Start-Sleep -Milliseconds 20 }
  $p.WaitForExit()
  $dec = @(Get-Content (Join-Path $tmp 'out.txt') | Where-Object { $_ -match '^\s*\d{4,6}\s' -and $_ -notmatch 'DecodeFinished' }).Count
  [pscustomobject]@{ cpu = $p.TotalProcessorTime.TotalSeconds; wall = ($p.ExitTime - $p.StartTime).TotalSeconds
    peak_ws = $p.PeakWorkingSet64 / 1MB; peak_priv = $peakPriv / 1MB; thread = $peakT; righe = $dec }
}
Remove-Item -Recurse -Force $tmp
$m = { param($x) [math]::Round(($rows.$x | Measure-Object -Average).Average, 2) }
$mx = { param($x) [math]::Round(($rows.$x | Measure-Object -Maximum).Maximum, 1) }
'{0,-8} file {1,2}  cpu media {2,6:N2} s  tempo {3,6:N2} s  picco WS max {4,6:N1} MB  privata max {5,6:N1} MB  thread max {6}  righe/file {7:N1}' -f `
  $Tag, $rows.Count, (& $m cpu), (& $m wall), (& $mx peak_ws), (& $mx peak_priv), (& $mx thread), (& $m righe)
