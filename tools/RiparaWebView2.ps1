# RiparaWebView2.ps1 - NBMODES-IC8TEM
# Controlla e ripara i componenti Microsoft Edge che servono alla chat EME di NBMODES:
#   1) Microsoft Edge WebView2 Runtime «Evergreen» (msedgewebview2.exe);
#   2) il browser Microsoft Edge (msedge.exe), che NBMODES usa per aprire emechat.com.
# Se Edge manca, NBMODES apre comunque la chat nel browser predefinito: questo script serve
# a rimettere Edge/WebView2 a posto quando danno l'errore «Impossibile trovare il file msedge».
#
# Uso: doppio clic su RiparaWebView2.cmd (chiede da solo i permessi di amministratore).
# Facoltativo: -Reinstalla per togliere e rimettere WebView2 anche se risulta installato.

param([switch]$Reinstalla)

$ErrorActionPreference = 'Stop'
$guid = '{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}'

function Versione {
    foreach ($k in "HKLM:\SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\$guid",
                   "HKLM:\SOFTWARE\Microsoft\EdgeUpdate\Clients\$guid",
                   "HKCU:\SOFTWARE\Microsoft\EdgeUpdate\Clients\$guid") {
        $pv = (Get-ItemProperty $k -ErrorAction SilentlyContinue).pv
        if ($pv -and $pv -ne '0.0.0.0') { return $pv }
    }
    return $null
}

function FileOk($pv) {
    foreach ($base in "${env:ProgramFiles(x86)}\Microsoft\EdgeWebView\Application", "$env:ProgramFiles\Microsoft\EdgeWebView\Application", "$env:LOCALAPPDATA\Microsoft\EdgeWebView\Application") {
        if (Test-Path (Join-Path $base "$pv\msedgewebview2.exe")) { return (Join-Path $base $pv) }
    }
    return $null
}

Write-Host "=== Microsoft Edge WebView2 Runtime ===" -ForegroundColor Cyan
$pv = Versione
$cartella = if ($pv) { FileOk $pv } else { $null }
if ($pv) { Write-Host "Registrata la versione $pv" } else { Write-Host "Non risulta installata." -ForegroundColor Yellow }
if ($pv -and -not $cartella) { Write-Host "Ma i suoi file mancano: va reinstallata." -ForegroundColor Yellow; $Reinstalla = $true }
if ($cartella) { Write-Host "File presenti in $cartella" }

if ($Reinstalla -and $pv) {
    $setup = Get-ChildItem "${env:ProgramFiles(x86)}\Microsoft\EdgeWebView\Application\*\Installer\setup.exe", "$env:ProgramFiles\Microsoft\EdgeWebView\Application\*\Installer\setup.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($setup) {
        Write-Host "Tolgo la copia rovinata di WebView2..."
        Start-Process $setup.FullName -ArgumentList '--uninstall --msedgewebview --system-level --force-uninstall' -Wait
        Start-Sleep 3
    }
}

if (-not $cartella -or $Reinstalla) {
    $exe = Join-Path $env:TEMP 'MicrosoftEdgeWebview2Setup.exe'
    Write-Host "Scarico l'installatore ufficiale da Microsoft (circa 2 MB)..."
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    Invoke-WebRequest 'https://go.microsoft.com/fwlink/p/?LinkId=2124703' -OutFile $exe -UseBasicParsing
    $firma = Get-AuthenticodeSignature $exe
    if ($firma.Status -ne 'Valid' -or $firma.SignerCertificate.Subject -notmatch 'Microsoft') {
        throw "L'installatore scaricato non ha una firma Microsoft valida: mi fermo."
    }
    Write-Host "Installo WebView2 (può durare un paio di minuti)..."
    $p = Start-Process $exe -ArgumentList '/silent /install' -Wait -PassThru
    Remove-Item $exe -Force -ErrorAction SilentlyContinue
    Start-Sleep 3
    $pv = Versione
    $cartella = if ($pv) { FileOk $pv } else { $null }
    if ($cartella) { Write-Host "Installata la versione $pv." -ForegroundColor Green }
    else { Write-Host "L'installazione non è riuscita (codice $($p.ExitCode))." -ForegroundColor Red }
} else {
    Write-Host "WebView2 è a posto: non serve reinstallarlo." -ForegroundColor Green
    Write-Host "Se la chat EME non parte ancora, riprova con: RiparaWebView2.cmd -Reinstalla"
}

Write-Host ""
Write-Host "=== Microsoft Edge (browser, per la chat EME di NBMODES) ===" -ForegroundColor Cyan
$edge = $null
foreach ($b in "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") {
    if (Test-Path $b) { $edge = $b; break }
}
if (-not $edge) { $cmd = Get-Command msedge.exe -ErrorAction SilentlyContinue; if ($cmd) { $edge = $cmd.Source } }
if ($edge) {
    Write-Host "Microsoft Edge presente: $edge" -ForegroundColor Green
    Write-Host "La chat EME si aprirà in Edge."
} else {
    Write-Host "Microsoft Edge non trovato (è questa la causa dell'errore «Impossibile trovare il file msedge»)." -ForegroundColor Yellow
    if (Get-Command winget -ErrorAction SilentlyContinue) {
        Write-Host "Lo installo con winget..."
        try { winget install --id Microsoft.Edge -e --accept-source-agreements --accept-package-agreements }
        catch { Write-Host "winget non è riuscito: scarica Edge da https://www.microsoft.com/it-it/edge" -ForegroundColor Yellow }
    } else {
        Write-Host "winget non disponibile: scarica Edge da https://www.microsoft.com/it-it/edge" -ForegroundColor Yellow
    }
    Write-Host "In ogni caso NBMODES apre la chat EME nel browser predefinito quando Edge manca."
}

Write-Host ""
Write-Host "Fatto. Richiudi e riapri NBMODES, poi riprova la chat EME." -ForegroundColor Cyan
