# Voce 888 e seguenti: banco del decoder FT8/FT4. Un processo per WAV, come la fase tardiva; piu' WAV insieme.
#   pwsh giro.ps1 -Exe <nbmodes-decoder.exe> -Nome <prova> -Gruppi a,b [-Env "A=1;B=2"] [-Modo tardiva|princ] [-Passo n] [-Salta n]
#                 [-Max n] [-Insieme 3] [-Ap [-Mio nominativo]]
# Legge <Wav>/<gruppo>/*.wav, scrive <Uscite>/<prova>/<gruppo>.jsonl: {f, rc, cpu, t, out:[righe]}. Riprende da dove era rimasto.
# -Pulito <cartella> (voce 889): princ ci lascia l'audio ripulito di ogni periodo, tardiva lo legge come in aria.
# princ = multithread della decodifica finale: un processo per blocco di 20 periodi di fila, cosi' ha la memoria fra i periodi.
param([string]$Exe,[string]$Nome,[string]$Gruppi,[string]$Env="",[string]$Modo="tardiva",[int]$Passo=1,[int]$Salta=0,[int]$Max=0,
      [int]$Insieme=3,[switch]$Ap,[string]$Mio="IC8TEM",[string]$Res="",[string]$Prio="BelowNormal",[int]$Fili=2,[string]$Pulito="",[string]$Uscite="C:/Users/IC8TEM/Documents/NBMODES-build/banco-888/righe",
      [string]$Wav="C:/Users/IC8TEM/Documents/NBMODES-build/bench-v750/wav",[string]$V1="C:/Users/IC8TEM/Documents/NBMODES-build/banco-795/gruppi/V1",
      [string]$Share="C:/NBMODES-IC8TEM/share/wsjtx",[string]$Dll="C:/Users/IC8TEM/Documents/NBMODES-build/bench-v750/dll")
$t0=[Diagnostics.Stopwatch]::StartNew()
foreach($g in $Gruppi.Split(',')){
  $d=if($g -like '20m*'){"$V1/$g"}else{"$Wav/$g"}
  $r="$Uscite/$Nome/$g.jsonl";[void](New-Item -ItemType Directory -Force (Split-Path $r))
  $fatti=@{};if(Test-Path $r){foreach($l in [IO.File]::ReadLines($r)){$fatti[($l|ConvertFrom-Json).f]=1}}
  $fl=@([IO.Directory]::GetFiles($d,'*.wav')|Sort-Object);$sc=@(for($i=$Salta;$i -lt $fl.Count;$i+=$Passo){$fl[$i]});if($Max -and $sc.Count -gt $Max){$sc=$sc[0..($Max-1)]}
  $sc=@($sc|Where-Object{-not $fatti["$g/"+[IO.Path]::GetFileName($_)]})
  $n=if($Modo -eq 'princ'){20}else{1};$lotti=@(for($i=0;$i -lt $sc.Count;$i+=$n){,@($sc[$i..([math]::Min($i+$n,$sc.Count)-1)])})
  $lotti|ForEach-Object -ThrottleLimit $Insieme -Parallel {
    $L=@($_);$g=$using:g;$tmp=Join-Path ([IO.Path]::GetTempPath()) ("b888-"+[guid]::NewGuid().ToString('N'));[void](New-Item -ItemType Directory $tmp)
    $ft4=$g -like 'ft4*';$o=if($ft4){@('-5','-p','7.5','-d','3')}else{@('-8','-p','15','-d','3')}
    if($using:Modo -eq 'princ' -and !$ft4){$o+=@('-M','-N',"$($using:Fili)",'-C','3','-E','3')}
    $i=[Diagnostics.ProcessStartInfo]::new($using:Exe);foreach($a in $o){$i.ArgumentList.Add($a)}
    foreach($a in @('-c',$(if($using:Ap){$using:Mio}else{''}),'-G',$(if($using:Ap){'JN70'}else{''}),'-r',$using:Share,'-a',$tmp,'-t',$tmp)+$L){$i.ArgumentList.Add($a)}
    $i.WorkingDirectory=$tmp;$i.UseShellExecute=$false;$i.CreateNoWindow=$true;$i.RedirectStandardOutput=$true;$i.RedirectStandardError=$true
    $i.Environment['PATH']="$($using:Dll);C:/msys64/ucrt64/bin;C:/Windows/System32;C:/Windows"
    if($using:Res){$rd="$($using:Res)/$g";[void](New-Item -ItemType Directory -Force $rd);$i.Environment['NBM_RES']="$rd/"+[IO.Path]::GetFileNameWithoutExtension($L[0])+'.res'}
    $pu=if($using:Pulito){"$($using:Pulito)/$g"}else{''}
    if($pu -and $using:Modo -eq 'princ'){[void](New-Item -ItemType Directory -Force $pu);[IO.File]::WriteAllText("$tmp/nbm_late_clean.cfg","2`n")}
    if($pu -and $using:Modo -ne 'princ'){$n0=[IO.Path]::GetFileNameWithoutExtension($L[0]);$i.Environment['NBM_FT8_CLEAN']="$pu/nbm_ft8_clean_"+$n0.Substring($n0.Length-6)+'.raw'}
    foreach($e in ($using:Env).Split(';')){if($e){$k,$v=$e.Split('=',2);$i.Environment[$k]=$v}}
    $s=[Diagnostics.Stopwatch]::StartNew();$p=[Diagnostics.Process]::Start($i);try{$p.PriorityClass=$using:Prio}catch{}
    $a=$p.StandardOutput.ReadToEndAsync();$b=$p.StandardError.ReadToEndAsync()
    if(!$p.WaitForExit(180000*$L.Count)){$p.Kill()};$p.WaitForExit()
    $cpu=[math]::Round($p.TotalProcessorTime.TotalSeconds/$L.Count,3);$righe=@($a.Result -split "`r?`n")
    foreach($f in $L){$nm=[IO.Path]::GetFileName($f);$u=$nm.Substring($nm.Length-10,6)
      # piu' WAV: la riga porta l'ora del suo periodo; uno solo: tutte
      $q=@($righe|Where-Object{$_ -match '^\s*\d{6}\s+-?\d+\s' -and ($L.Count -eq 1 -or $_.Trim().StartsWith($u))})
      [ordered]@{f="$g/$nm";rc=$p.ExitCode;cpu=$cpu;t=[math]::Round($s.Elapsed.TotalSeconds/$L.Count,2);out=$q;err=$b.Result.Substring(0,[math]::Min(300,$b.Result.Length))}|ConvertTo-Json -Compress}
    if($pu -and $using:Modo -eq 'princ'){Move-Item -Force "$tmp/nbm_ft8_clean_*.raw" $pu}
    Remove-Item -Recurse -Force $tmp
  }|Add-Content -Encoding utf8NoBOM $r
  "$Nome $g $($sc.Count) periodi, $([math]::Round($t0.Elapsed.TotalSeconds)) s"
}
