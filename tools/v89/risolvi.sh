#!/usr/bin/env bash
# voce 89: dai campioni di campiona.exe ai nomi delle funzioni di nbmodes.exe (tabella dei simboli, nm: il
# binario Release non ha DWARF). Uso: risolvi.sh <campioni.txt> <nbmodes.exe> [filtro]
set -e
S="$1"; EXE="$2"; export PATH=/c/msys64/ucrt64/bin:$PATH
T=$(mktemp)
nm -C --defined-only "$EXE" | grep -E ' [TtWw] ' | sort > "$T"
node -e 'const fs=require("fs");
const ib=0x140000000;
const syms=fs.readFileSync(process.argv[1],"utf8").trim().split("\n").map(l=>[parseInt(l.slice(0,16),16)-ib,l.slice(19)]).sort((a,b)=>a[0]-b[0]);
const name=r=>{let lo=0,hi=syms.length-1;while(lo<hi){const m=(lo+hi+1)>>1;if(syms[m][0]<=r)lo=m;else hi=m-1;}return syms[lo][1].replace(/\(.*$/,"");};
const lines=fs.readFileSync(process.argv[2],"utf8").trim().split("\n");
const excl=new Map(),incl=new Map(),leaf=new Map();
for (const l of lines){const fr=l.split(" ").slice(1);
 const lf=fr[0]?fr[0].replace(/\+.*/,""):"?";leaf.set(lf,(leaf.get(lf)||0)+1);
 const ours=fr.filter(f=>f.startsWith("nbmodes.exe+")).map(f=>name(parseInt(f.slice(12),16)-1));
 if(ours.length) excl.set(ours[0],(excl.get(ours[0])||0)+1);
 for(const f of new Set(ours)) incl.set(f,(incl.get(f)||0)+1);}
const top=(mp,n)=>[...mp].sort((a,b)=>b[1]-a[1]).slice(0,n).map(([k,v])=>String(v).padStart(6)+"  "+k.slice(0,150)).join("\n");
console.log("campioni",lines.length,"\n== foglia (modulo)\n"+top(leaf,8)+"\n== prima funzione nostra\n"+top(excl,25)+"\n== inclusivo\n"+top(incl,45));' "$T" "$S"
rm -f "$T"
