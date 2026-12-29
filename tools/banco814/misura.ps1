# Voce 814: tempo, CPU e picco di RAM, un programma per volta, un processo per periodo (come un avvio a freddo) e tutti in fila.
#   pwsh misura.ps1 -Config config.json -Uscita file.csv [-Giri 3] [-Core 0xFF]    -Core 0x5 imita un PC con 2 core
param([string]$Config,[string]$Uscita,[int]$Giri=3,[int]$Core=0xFF,[int]$Fili=6,[int]$Quanti=12)
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
public static class Mem { [StructLayout(LayoutKind.Sequential)] public struct C { public uint cb, pf; public UIntPtr picco, ws, a, b, c, d, pagefile, piccoPagefile; }
 [DllImport("psapi.dll")] static extern bool GetProcessMemoryInfo(IntPtr h, out C c, uint n);
 public static double Picco(IntPtr h) { C c; return GetProcessMemoryInfo(h, out c, (uint)Marshal.SizeOf(typeof(C))) ? c.picco.ToUInt64() / 1048576.0 : -1; } }
'@
$c=Get-Content $Config -Raw | ConvertFrom-Json; $W="$($c.wav)/ft8-vere"
$F=@(Get-ChildItem $W -Filter *.wav | Sort-Object Name | Select-Object -First $Quanti | ForEach-Object Name)
$t=Join-Path ([IO.Path]::GetTempPath()) "b814m-$PID"; New-Item -ItemType Directory $t | Out-Null; Copy-Item $c.allcall "$t/ALLCALL7.TXT"
$ws="-c `"''`" -a `"$t`" -t `"$t`""; $nb="-c `"`" -G `"`" -r $($c.share) -a `"$t`" -t `"$t`""
$chi=[ordered]@{ 'WS Normal'=@($c.ws,"-8 -p 15 -d 2 $ws"); 'WS Deep'=@($c.ws,"-8 -p 15 -d 3 $ws"); 'WS multithread'=@($c.ws,"-8 -p 15 -d 3 -M -N $Fili -C 3 -E 3 $ws"); 'WS multithread, 1 filo'=@($c.ws,"-8 -p 15 -d 3 -M -N 1 -C 3 -E 3 $ws")
  'NBMODES principale'=@($c.nbm,"-8 -p 15 -d 3 -M -N $Fili -C 3 -E 3 $nb"); 'NBMODES beta8 tardiva'=@($c.nbm,"-8 -p 15 -d 3 $nb"); 'NBMODES MSHV'=@($c.mshv,'') }
$occ={ (Get-CimInstance Win32_PerfFormattedData_PerfOS_Processor -Filter "Name='_Total'").PercentProcessorTime }
$env:MSHV_MODO='FT8'; $env:PATH="$(Split-Path $c.ws);$(Split-Path $c.nbm);C:/Windows/System32;C:/Windows"
function Lancia($exe,$arg){ $p=[Diagnostics.Process]::new(); $i=$p.StartInfo; $i.FileName=$exe; $i.Arguments=$arg; $i.WorkingDirectory=$W; $i.UseShellExecute=$false; $i.CreateNoWindow=$true; $i.RedirectStandardOutput=$true; $i.RedirectStandardError=$true
  $s=[Diagnostics.Stopwatch]::StartNew(); [void]$p.Start(); $p.ProcessorAffinity=[IntPtr]$Core; $h=$p.Handle; $o=$p.StandardOutput.ReadToEndAsync(); $e=$p.StandardError.ReadToEndAsync(); $p.WaitForExit()
  [pscustomobject]@{ s=$s.Elapsed.TotalSeconds; cpu=$p.TotalProcessorTime.TotalSeconds; ram=[Mem]::Picco($h); rc=$p.ExitCode } }
'giro;programma;occupato_prima;s_per_periodo;cpu_per_periodo;ram_mb;rc' | Set-Content $Uscita
foreach($n in $chi.Keys){ if($n -ne 'NBMODES MSHV'){ [void](Lancia $chi[$n][0] "$($chi[$n][1]) $($F[0])") } }   # prepara le tabelle FFTW
for($g=1;$g -le $Giri;$g++){ foreach($n in $chi.Keys){ $q=& $occ; $x=$chi[$n]
  if($n -eq 'NBMODES MSHV' -or $n -eq 'NBMODES beta8 tardiva'){ $r=@($F | ForEach-Object { Lancia $x[0] "$($x[1]) $_" }) } else { $r=@(Lancia $x[0] "$($x[1]) $($F -join ' ')") }
  $z=[pscustomobject]@{ s=($r.s|Measure-Object -Sum).Sum/$F.Count; cpu=($r.cpu|Measure-Object -Sum).Sum/$F.Count; ram=($r.ram|Measure-Object -Maximum).Maximum; rc=($r.rc|Measure-Object -Maximum).Maximum }
  ('{0};{1};{2};{3:N2};{4:N2};{5:N0};{6}' -f $g,$n,$q,$z.s,$z.cpu,$z.ram,$z.rc) | Tee-Object -Append $Uscita } }
Remove-Item -Recurse -Force $t
