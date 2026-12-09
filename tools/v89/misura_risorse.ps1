# NBMODES-IC8TEM voce 89: misura CPU, RAM, thread e blocchi della finestra per processo.
# Solo --test-mode con un rig-name di prova: niente radio vera, niente trasmissione.
# Uso: pwsh tools/v89/misura_risorse.ps1 -Exe <cartella con nbmodes.exe> -Rig laytest-v89 -Mode FT8 -Seconds 120 -Out risultato.csv
param (
  [Parameter(Mandatory)] [string] $Exe,
  [string] $Rig = 'laytest-v89',
  [string] $Mode = 'FT8',
  [int] $Seconds = 120,
  [int] $Warmup = 20,
  [string] $Out = 'misura.csv',
  [switch] $Gui,   # NBM_TEST_GUI=1 (barre e viste come le vede l'utente)
  [string] $WavStart = ''   # prova con decodifica: WAV di partenza (sola lettura); si decodificano i file dopo, nella stessa cartella
)
$ErrorActionPreference = 'Stop'
$B = 'C:\Users\IC8TEM\Documents\NBMODES-build'
$env:PATH = "$B\hamlib-prefix\bin;$B\fftw-prefix\bin;C:\msys64\ucrt64\bin;" + $env:PATH
# prova con decodifica: aggancio di prova in nbmodes (solo --test-mode), parte dopo 15 s quando il decoder e' pronto
if ($WavStart) { $env:NBM_TEST_WAVSTART = $WavStart } else { Remove-Item Env:NBM_TEST_WAVSTART -ErrorAction SilentlyContinue }
if ($Gui) { $env:NBM_TEST_GUI = '1' } else { Remove-Item Env:NBM_TEST_GUI -ErrorAction SilentlyContinue }

# modo di partenza nel profilo di prova ([Common] Mode=)
$profDir = Join-Path $env:LOCALAPPDATA "qttest\NBMODES-IC8TEM - $Rig - test"
$ini = Join-Path $profDir "NBMODES-IC8TEM - $Rig - test.ini"
if (Test-Path $ini) {
  $lines = [System.Collections.Generic.List[string]] (Get-Content $ini -Encoding utf8)
  $i = $lines.IndexOf('[Common]')
  $m = $lines.FindIndex({ param($l) $l -like 'Mode=*' })
  if ($m -ge 0) { $lines[$m] = "Mode=$Mode" }
  elseif ($i -ge 0) { $lines.Insert($i + 1, "Mode=$Mode") }
  else { $lines.Add('[Common]'); $lines.Add("Mode=$Mode") }
  Set-Content $ini $lines -Encoding utf8
}
$allTxt = Join-Path $profDir '-ALL.TXT'   # in --test-mode il nome ha davanti il prefisso vuoto
$all0 = if (Test-Path $allTxt) { @(Get-Content $allTxt).Count } else { 0 }

Add-Type -Namespace V89 -Name W -MemberDefinition @'
[DllImport("user32.dll", SetLastError=true)]
public static extern System.IntPtr SendMessageTimeout(System.IntPtr hWnd, uint Msg, System.UIntPtr wParam, System.IntPtr lParam, uint fuFlags, uint uTimeout, out System.UIntPtr lpdwResult);
'@

$p = Start-Process -FilePath (Join-Path $Exe 'nbmodes.exe') -ArgumentList '--test-mode', "--rig-name=$Rig" -WorkingDirectory $Exe -PassThru
$ncpu = [Environment]::ProcessorCount
$rows = [System.Collections.Generic.List[object]]::new()
$prev = @{}
$pings = [System.Collections.Generic.List[double]]::new()
$sw = [Diagnostics.Stopwatch]::StartNew()
$end = $Warmup + $Seconds
while ($sw.Elapsed.TotalSeconds -lt $end -and -not $p.HasExited) {
  $t0 = $sw.Elapsed.TotalSeconds
  # 10 ping della finestra (WM_NULL) in un secondo: quanto tarda a rispondere il thread della GUI
  for ($k = 0; $k -lt 10; $k++) {
    $p.Refresh()
    $h = $p.MainWindowHandle
    if ($h -ne [IntPtr]::Zero) {
      $ps = [Diagnostics.Stopwatch]::StartNew()
      $r = [UIntPtr]::Zero
      [void][V89.W]::SendMessageTimeout($h, 0, [UIntPtr]::Zero, [IntPtr]::Zero, 0, 10000, [ref]$r)
      if ($t0 -ge $Warmup) { $pings.Add($ps.Elapsed.TotalMilliseconds) }
    }
    $rest = 100 - $ps.Elapsed.TotalMilliseconds
    if ($rest -gt 1) { Start-Sleep -Milliseconds ([int]$rest) }
  }
  $now = $sw.Elapsed.TotalSeconds
  $kids = @(Get-CimInstance Win32_Process -Filter "ParentProcessId=$($p.Id)" | ForEach-Object { $_.ProcessId })
  foreach ($procId in @($p.Id) + $kids) {
    $q = Get-Process -Id $procId -ErrorAction SilentlyContinue
    if (-not $q) { continue }
    $cpu = $q.TotalProcessorTime.TotalSeconds
    if ($prev.ContainsKey($procId) -and $now -ge $Warmup) {
      $d = $prev[$procId]
      $rows.Add([pscustomobject]@{
        t = [math]::Round($now - $Warmup, 1); nome = $q.ProcessName; pid = $procId
        cpu_core_pct = [math]::Round(100 * ($cpu - $d.cpu) / ($now - $d.t), 1)
        ws_mb = [math]::Round($q.WorkingSet64 / 1MB, 1); priv_mb = [math]::Round($q.PrivateMemorySize64 / 1MB, 1)
        thread = $q.Threads.Count; handle = $q.HandleCount })
    }
    $prev[$procId] = @{ cpu = $cpu; t = $now }
  }
}
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; Get-CimInstance Win32_Process -Filter "ParentProcessId=$($p.Id)" | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue } }
$rows | Export-Csv $Out -NoTypeInformation -Encoding utf8

# riassunto per nome di processo
$sum = foreach ($g in ($rows | Group-Object nome)) {
  $c = $g.Group.cpu_core_pct | Measure-Object -Average -Maximum
  $ws = $g.Group.ws_mb | Measure-Object -Average -Maximum
  $pv = $g.Group.priv_mb | Measure-Object -Average -Maximum -Minimum
  [pscustomobject]@{ processo = $g.Name; cpu_media = [math]::Round($c.Average, 1); cpu_picco = $c.Maximum
    ws_medio = [math]::Round($ws.Average, 0); ws_max = $ws.Maximum; priv_max = $pv.Maximum
    priv_crescita = [math]::Round($pv.Maximum - ($g.Group | Select-Object -First 1).priv_mb, 1)
    thread_max = ($g.Group.thread | Measure-Object -Maximum).Maximum }
}
$sorted = $pings | Sort-Object
$n = $sorted.Count
$finestra = if ($n) { [pscustomobject]@{ ping_n = $n; mediana_ms = [math]::Round($sorted[[int]($n / 2)], 1)
    p99_ms = [math]::Round($sorted[[int]([math]::Min($n - 1, $n * 0.99))], 1); max_ms = [math]::Round($sorted[$n - 1], 1)
    oltre_100ms = @($sorted | Where-Object { $_ -gt 100 }).Count; oltre_500ms = @($sorted | Where-Object { $_ -gt 500 }).Count } }
"== $Mode  ($Seconds s dopo $Warmup s di avvio, $ncpu thread logici; cpu in % di un core)"
$sum | Format-Table -AutoSize | Out-String -Width 200
"finestra (WM_NULL):"; $finestra | Format-Table -AutoSize | Out-String -Width 200
if ($WavStart) {
  $all1 = if (Test-Path $allTxt) { @(Get-Content $allTxt).Count } else { 0 }
  "decodifica: righe nuove in ALL.TXT del profilo di prova: $($all1 - $all0)"
}
