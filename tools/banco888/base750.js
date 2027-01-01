// quanti segnali simulati legge oggi ogni motore (righe della voce 750), sui primi n file: node base750.js n gruppo,...
const fs=require('fs'),D='C:/Users/IC8TEM/Documents/NBMODES-build/bench-v750/',V=JSON.parse(fs.readFileSync(D+'verita.json'));
const [,,N,G]=process.argv,n=s=>s.replace(/[<>]/g,'').replace(/\s+/g,' ').trim();
for(const m of ['m13','b13','mshv','dec94'])console.log(m.padEnd(6),G.split(',').map(g=>{const F=new Map();for(const d of [m])if(fs.existsSync(`${D}ris/${d}`))for(const f of fs.readdirSync(`${D}ris/${d}`))if(f.startsWith(g+'.'))for(const l of fs.readFileSync(`${D}ris/${d}/${f}`,'utf8').split('\n').filter(Boolean)){const j=JSON.parse(l);F.set(j.f,[].concat(j.out||[]).map(n).join('|'));}
 const k=[...F.keys()].sort().slice(0,+N);return `${g}: ${k.filter(f=>V[f].sig.length===1&&F.get(f).includes(V[f].sig[0].m)).length}/${k.length}`;}).join('  '));
