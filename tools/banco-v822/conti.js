const fs=require('fs');process.chdir('C:/Users/IC8TEM/Documents/NBMODES-build/bench-v822/run');
// intervallo di Wilson 95% e totali senza limiti di tempo
const W=(k,n)=>{const z=1.96,p=k/n,d=1+z*z/n,c=p+z*z/2/n,s=z*Math.sqrt(p*(1-p)/n+z*z/4/n/n);return [(c-s)/d,(c+s)/d].map(x=>(100*x).toFixed(1))};
let T={n:0,b:0,p:0,l:0};
for(const f of ['mappa1','misura2','misura3','larghe7','tempi6','controllo10']){let slow=false,cmd='';
 for(const r of fs.readFileSync(f+'.txt','utf8').split(/\r?\n/)){
  if(r[0]=='#'){cmd=r;slow=/tutte 0 0 [34]/.test(r)}
  const m=r.match(/^R (\w)\s+(\d+)\s+([\d.]+) (\w)\s+([\d.]+)\s+([-\d.]+)\s+(\d+) N\s*(\d+) lette\s*(\d+)\s*(\d+) piu\s*(\d+) perse\s*(\d+) .*cand\s*(\d+)\s*(\d+) .*cpu\s*([\d.]+)\s*([\d.]+)/);if(!m)continue;
  const [,s,tr,dop,sh,dr,snr,md,n,a,b,p,l,ca,,c0,c1]=m;const v=/IBWA|SMIN/.exec(cmd)||'';
  if(!slow&&f!='controllo10'&&!v){T.n+=+n;T.b+=+a;T.p+=+p;T.l+=+l}
  console.log([f,v+'',slow?'lento':'',tr+s,dop,sh,dr,snr,'N'+n,'cand '+ca,a+' -> '+b,'+'+p+' ['+W(+p,+n)+']','-'+l,'cpu '+c0+' '+c1+' '+(100*(c1/c0-1)).toFixed(0)+'%'].join(' | '))}}
console.log(T,'perse <',(100*(1-Math.pow(.05,1/T.b))).toFixed(3)+'% delle righe di oggi');
for(const f of ['vere5','vere9']){let cur='',S={};for(const r of fs.readFileSync(f+'.txt','utf8').split(/\r?\n/)){if(r[0]=='#')cur=r.slice(11,120);const m=r.match(/^FALSA (\d) (\d+) .*?\d\d[A-E]  (.*)$/);if(m){(S[cur]??={0:new Set,1:new Set})[m[1]].add(m[2]+m[3].trim())}}
 for(const k in S)console.log(k.slice(-60),S[k][0].size,S[k][1].size,'perse',[...S[k][0]].filter(x=>!S[k][1].has(x)).length)}
