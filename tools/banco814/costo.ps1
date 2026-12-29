# Voce 814: secondi di CPU e picco di RAM per periodo, prima e dopo, giri alternati.  pwsh costo.ps1 <config.json> <prima.exe> <dopo.exe> [-Giri 3] [-Core 0xC0] [-Ws]
param([string]$Config,[string]$Prima,[string]$Dopo,[int]$Giri=3,[int]$Core=0xC0,[switch]$Ws)
$c=Get-Content $Config -Raw | ConvertFrom-Json; $t=(New-Item -ItemType Directory (Join-Path ([IO.Path]::GetTempPath()) "b814c-$PID")).FullName
$env:PATH="$(Split-Path $c.nbm);C:/Windows/System32;C:/Windows"; $nb="-c `"`" -G `"`" -r $($c.share) -a `"$t`" -t `"$t`""
function Lancia($exe,$arg,$dir){ $p=[Diagnostics.Process]::new(); $i=$p.StartInfo; $i.FileName=$exe; $i.Arguments=$arg; $i.WorkingDirectory=$dir; $i.UseShellExecute=$false; $i.CreateNoWindow=$true; $i.RedirectStandardOutput=$true; $i.RedirectStandardError=$true
  [void]$p.Start(); $p.ProcessorAffinity=[IntPtr]$Core; $e=$p.StandardError.ReadToEndAsync(); $o=$p.StandardOutput.ReadToEndAsync(); $r=0; while(-not $p.WaitForExit(200)){ try{$p.Refresh(); $r=[math]::Max($r,$p.PeakWorkingSet64)}catch{} }; [pscustomobject]@{cpu=$p.TotalProcessorTime.TotalSeconds; ram=$r/1MB; rc=$p.ExitCode} }
$prove=@(@('FT4 vero','ft4-vere','-5 -p 7 -d 3',40),@('FT4 affollato','ft4-folla2','-5 -p 7 -d 3',60),@('FT8 vero','ft8-pezzo','-8 -p 15 -d 3 -M -N 6 -C 3 -E 3',12))
foreach($q in $prove){ $dir="$($c.wav)/$($q[1])"; $f=@(Get-ChildItem $dir -Filter *.wav | Sort-Object Name | Select-Object -First $q[3] | % Name) -join ' '
  for($g=1;$g -le $Giri;$g++){ $chi=@(@('prima',$Prima,$nb),@('dopo',$Dopo,$nb)); if($Ws){ $chi+=,@('WS',$c.ws,"-c `"''`" -a `"$t`" -t `"$t`"") }
    foreach($x in $chi){ $r=Lancia $x[1] "$($q[2]) $($x[2]) $f" $dir; '{0};giro {1};{2};CPU s/periodo {3:N2};RAM MB {4:N0};rc {5}' -f $q[0],$g,$x[0],($r.cpu/$q[3]),$r.ram,$r.rc } } }
