// IC8TEM-Claude (25/12, voce 781): scene EME per il banco Q65 (tools/banco-q65.mjs, voce 779): segnali di q65sim a 0 dB meno il
// loro rumore, riscalati e sommati su un rumore nuovo col seme fisso. Risultati: docs/MISURA-Q65-FTOL-EME.md.
// Uso: node tools/banco-q65-scene-eme.mjs Q65SIM CARTELLA_VUOTA PERIODI PERIODI_DI_RUMORE (le DLL devono essere nel PATH)
import fs from 'node:fs'; import path from 'node:path'; import {spawnSync} from 'node:child_process';
const [,,sim,out,ns,rs]=process.argv, N=+ns, R=+rs, LEN=720000;
const A='W9XYZ EN37', B=['G4ABC IO91','DL7ACA JO40','PA0XYZ JO22','OK1TEH JO70','SM7GVF JO77','VK3AXB QF22','JA1ABC PM95'];
// [nome, sottomodo, allargamento, [[chi, Hz, dB]...]]
const SC=[];
for(const d of [22,27,30]) SC.push([`60A_S1_dx_${d}`,'A',2,[[A,1000,-d]]]);
SC.push(['60C_S1_dx_26','C',10,[[A,1000,-26]]],['60D_S1_dx_24','D',30,[[A,1000,-24]]]);
for(const d of [22,25,27]) SC.push([`60A_S2_nuovo_${d}`,'A',2,[[A,1000,-d]]]);
SC.push(['60C_S2_nuovo_24','C',10,[[A,1000,-24]]],['60D_S2_nuovo_22','D',30,[[A,1000,-22]]]);
for(const d of [22,25,27]) SC.push([`60A_S3_lontano_${d}`,'A',2,[[A,1900,-d]]]);
SC.push(['60A_S4_tre','A',2,[[A,1000,-26],[B[0],1500,-15],[B[1],2100,-26]]],
        ['60C_S4_tre','C',10,[[A,1000,-24],[B[0],1500,-13],[B[1],2100,-24]]]);
const P=[[A,700],[B[0],850],[B[1],1000],[B[2],1150],[B[3],1400],[B[4],1650],[B[5],1900],[B[6],2200]];
for(const d of [24,27,30]) SC.push([`60A_S5_pileup_${d}`,'A',2,P.map(([m,f])=>[m,f,-d])]);
SC.push(['60A_S6_accanto','A',2,[[A,1000,-12],[B[0],1050,-25]]]);
let s=0; const rnd=()=>{s=(s+0x6D2B79F5)|0;let t=Math.imul(s^s>>>15,1|s);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296;};
const noise=()=>{const x=new Float32Array(LEN);for(let i=0;i<LEN;i+=2){const r=100*Math.sqrt(-2*Math.log(1-rnd())),a=2*Math.PI*rnd();x[i]=r*Math.cos(a);x[i+1]=r*Math.sin(a);}return x;};
const tmp=path.resolve(out,'..','tmp-sim');
const run=(d,msg,sm,f,sp,db)=>{fs.mkdirSync(d,{recursive:true});const r=spawnSync(sim,[msg,sm,f,sp,2.5,0,1,60,1,N,db].map(String),{cwd:d,env:{...process.env,Q65SIM_SHAPE:''}});
  const w=fs.readdirSync(d).filter(x=>x.endsWith('.wav')).sort();if(r.status||w.length!==N)throw Error('q65sim '+r.status+r.stderr);return w;};
const rd=f=>{const b=fs.readFileSync(f);return new Int16Array(b.buffer.slice(b.byteOffset+44,b.byteOffset+44+2*LEN));};
let names,head;const cache=new Map();
const clean=(m,sm,f,sp)=>{const k=[m,sm,f,sp].join('|');if(!cache.has(k)){const d=path.join(tmp,'s'+cache.size),nk='n'+sm+sp;
  if(!cache.has(nk)){names=run(path.join(tmp,nk),'K1ABC W9XYZ EN37',sm,1000,sp,-99);cache.set(nk,path.join(tmp,nk));head=fs.readFileSync(path.join(tmp,nk,names[0])).subarray(0,44);}
  run(d,'K1ABC '+m,sm,f,sp,0);cache.set(k,[d,cache.get(nk)]);}return cache.get(k);};
const att={},save=(dir,name,x)=>fs.writeFileSync(path.join(dir,name),Buffer.concat([head,Buffer.from(Int16Array.from(x,v=>Math.max(-32767,Math.min(32767,Math.round(v)))).buffer)]));
fs.mkdirSync(out,{recursive:true});
SC.forEach(([nome,sm,sp,sig],q)=>{const dir=path.join(out,nome);fs.mkdirSync(dir,{recursive:true});att[nome]={'*':sig.map(x=>'K1ABC '+x[0])};
  const src=sig.map(([m,f])=>clean(m,sm,f,sp));
  for(let i=0;i<N;i++){s=1000*(q+1)+i;const x=noise();sig.forEach(([, ,db],k)=>{const j=(i+3*k)%N,a=rd(path.join(src[k][0],names[j])),n=rd(path.join(src[k][1],names[j])),g=10**(db/20);
    for(let t=0;t<LEN;t++)x[t]+=g*(a[t]-n[t]);});save(dir,names[i],x);}});
for(let q=0;q*30<R;q++){const nome=`60${'ACD'[q%3]}_S7_rumore_${q}`,dir=path.join(out,nome);fs.mkdirSync(dir,{recursive:true});att[nome]={'*':[]};
  for(let i=0;i<30;i++){s=9e6+1000*q+i;save(dir,`000000_${String(2*i).padStart(4,'0')}.wav`,noise());}}
fs.writeFileSync(path.join(out,'attesi.json'),JSON.stringify({completi:true,gruppi:att}));fs.rmSync(tmp,{recursive:true});
