# IC8TEM-Claude (29/12, voce 816, IC8TEM: «per la 1.18 voglio queste distribuzioni»): archivio di Windows senza
# installazione, con gli stessi file dell'installatore. Lo usano build-windows.yml (64 bit) e nbmodes-win32.yml (32 bit, su
# Linux): PowerShell 7 c'e' su tutte e due le macchine di GitHub.
#
# Uso: pwsh fai-portatile-windows.ps1 -Origine <cartella dell'installatore> -Uscita <file.zip> -Versione <v> -Bit 64|32
param (
  [Parameter(Mandatory)] [string] $Origine,
  [Parameter(Mandatory)] [string] $Uscita,
  [Parameter(Mandatory)] [string] $Versione,
  [Parameter(Mandatory)] [ValidateSet('64', '32')] [string] $Bit
)
$ErrorActionPreference = 'Stop'
$Origine = (Resolve-Path $Origine).Path
$Uscita = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Uscita)
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Uscita) | Out-Null
if (-not (Test-Path (Join-Path $Origine 'bin/nbmodes.exe'))) { throw "manca bin/nbmodes.exe in $Origine" }

$lavoro = Join-Path ([IO.Path]::GetTempPath()) ("nbm-portatile-" + [guid]::NewGuid().ToString('N'))
$cima = Join-Path $lavoro "NBMODES-IC8TEM-$Versione"
try {
  New-Item -ItemType Directory -Path $cima | Out-Null
  Get-ChildItem -LiteralPath $Origine -Force | Where-Object { $_.Name -ne 'Uninstall.exe' } | Copy-Item -Destination $cima -Recurse -Force

  $crlf = "`r`n"
  [IO.File]::WriteAllText((Join-Path $cima 'NBMODES.cmd'), ('@echo off', 'start "" "%~dp0bin\nbmodes.exe" %*', '' -join $crlf))

  $win7 = if ($Bit -eq '64') { @(
      'Windows 7 SP1, 8 e 8.1: serve l''aggiornamento di Microsoft KB2999226 (Universal C Runtime).',
      'Senza, Windows dice che manca un file api-ms-win-crt-....dll. Su Windows 10 e 11 c''e'' gia''.')
  } else { @('Windows 7 SP1, 8 e 8.1: non serve altro.') }
  $win7en = if ($Bit -eq '64') { @(
      'Windows 7 SP1, 8 and 8.1: Microsoft update KB2999226 (Universal C Runtime) is required.',
      'Without it Windows reports a missing api-ms-win-crt-....dll file. Windows 10 and 11 already have it.')
  } else { @('Windows 7 SP1, 8 and 8.1: nothing else is needed.') }
  $righe = @(
    "NBMODES-IC8TEM $Versione - Windows $Bit bit, senza installazione",
    '[English below]',
    '',
    '1. Estrai tutto lo zip in una cartella dove puoi scrivere (non in Programmi).',
    '2. Doppio clic su NBMODES.cmd, oppure su bin\nbmodes.exe.',
    '',
    'Impostazioni e log NON stanno in questa cartella: vanno nel tuo profilo di Windows, come per la',
    'versione installata, e sono gli stessi. Per togliere il programma basta cancellare la cartella.',
    'I driver delle radio sono in "drivers": si installano a mano, se servono.') + $win7 + @(
    '',
    '------------------------------------------------------------------------------------------',
    '',
    "NBMODES-IC8TEM $Versione - Windows $Bit-bit, no installation",
    '',
    '1. Extract the whole zip into a folder you can write to (not Program Files).',
    '2. Double-click NBMODES.cmd, or bin\nbmodes.exe.',
    '',
    'Settings and log are NOT in this folder: they are in your Windows profile, the same ones used by the',
    'installed version. To remove the program just delete the folder.',
    'Radio drivers are in "drivers": install them by hand if you need them.') + $win7en + @(
    '',
    'https://github.com/ic8tem/NBMODES-IC8TEM', '')
  [IO.File]::WriteAllText((Join-Path $cima 'LEGGIMI-READ-ME.txt'), ($righe -join $crlf))

  if (Test-Path -LiteralPath $Uscita) { Remove-Item -LiteralPath $Uscita }
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  [IO.Compression.ZipFile]::CreateFromDirectory($lavoro, $Uscita, [IO.Compression.CompressionLevel]::Optimal, $false)
  $zip = [IO.Compression.ZipFile]::OpenRead($Uscita)
  try {
    $atteso = @(Get-ChildItem -LiteralPath $cima -Recurse -File -Force).Count
    $dentro = @($zip.Entries | Where-Object { $_.Name }).Count
    if ($dentro -ne $atteso) { throw "nello zip ci sono $dentro file invece di $atteso" }
    if (-not ($zip.Entries | Where-Object { $_.FullName -eq "NBMODES-IC8TEM-$Versione/bin/nbmodes.exe" })) { throw 'nbmodes.exe non e'' al suo posto nello zip' }
  } finally { $zip.Dispose() }
  '{0}: {1} file, {2:n1} MB' -f $Uscita, $dentro, ((Get-Item -LiteralPath $Uscita).Length / 1MB)
} finally {
  if (Test-Path -LiteralPath $lavoro) { Remove-Item -LiteralPath $lavoro -Recurse -Force }
}
