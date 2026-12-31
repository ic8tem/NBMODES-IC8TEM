# Voce 914: CPU del decoder tardivo prima e dopo, alternati sugli stessi periodi, su due soli core.
#   pwsh cpu.ps1 -Prima a.exe -Dopo b.exe -Fase 1|0 [-Core 3 = maschera di affinita'] [-N 12]
param([string]$Prima,[string]$Dopo,[string]$Fase="1",[int]$Core=3,[int]$N=12)
$G="C:/Users/IC8TEM/Documents/NBMODES-build/banco-795/gruppi/V1/20m-4";$c=@{Prima=0.;Dopo=0.};$t=@{Prima=0.;Dopo=0.};$r=@{Prima=0;Dopo=0}
$W=@([IO.Directory]::GetFiles($G,'*.wav')|Sort-Object);$k=0
foreach($w in 0..($N-1)|ForEach-Object{$W[[int]($_*($W.Count-1)/$N)]}){
  foreach($q in $(if($k++%2){'Dopo','Prima'}else{'Prima','Dopo'})){
    $Tmp=Join-Path ([IO.Path]::GetTempPath()) ("c914-"+[guid]::NewGuid().ToString('N'));[void](New-Item -ItemType Directory $Tmp)
    $i=[Diagnostics.ProcessStartInfo]::new($(if($q -eq 'Prima'){$Prima}else{$Dopo}))
    foreach($a in '-8','-p','15','-d','3','-c','IC8TEM','-G','JN70','-x','JA1XYZ','-f','1500','-r','C:/NBMODES-IC8TEM/share/wsjtx','-a',$Tmp,'-t',$Tmp,$w){$i.ArgumentList.Add($a)}
    $i.WorkingDirectory=$Tmp;$i.UseShellExecute=$false;$i.CreateNoWindow=$true;$i.RedirectStandardOutput=$true;$i.Environment['NBM_FT8_PHASE']=$Fase
    $i.Environment['PATH']="C:/Users/IC8TEM/Documents/NBMODES-build/bench-v750/dll;C:/msys64/ucrt64/bin;C:/Windows/System32;C:/Windows"
    $s=[Diagnostics.Stopwatch]::StartNew();$p=[Diagnostics.Process]::Start($i);try{$p.ProcessorAffinity=[IntPtr]$Core}catch{}
    $o=$p.StandardOutput.ReadToEnd();$p.WaitForExit();$c[$q]+=$p.TotalProcessorTime.TotalSeconds;$t[$q]+=$s.Elapsed.TotalSeconds;$r[$q]+=@($o -split "`n"|Where-Object{$_ -match '^\s*\d{6}\s'}).Count
    Remove-Item -Recurse -Force $Tmp } }
"fase $Fase, core $Core, $N periodi: CPU prima {0:f3} dopo {1:f3} s a periodo; tempo {2:f2} {3:f2}; righe {4} {5}" -f ($c.Prima/$N),($c.Dopo/$N),($t.Prima/$N),($t.Dopo/$N),$r.Prima,$r.Dopo
