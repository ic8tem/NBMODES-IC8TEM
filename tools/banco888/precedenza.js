// Voce 917: node precedenza.js <elenco>   (righe «gruppo/periodo.wav CHIAMATO CHI-CHIAMA»). Ogni periodo si rifa' col nominativo del
// chiamato e poco tempo per il passaggio: quante di quelle righe escono col decoder vecchio e col nuovo (banco-888/dec-*.exe)
const fs=require('fs'),os=require('os'),path=require('path'),{spawn}=require('child_process'),B='C:/Users/IC8TEM/Documents/NBMODES-build/';
const L=fs.readFileSync(process.argv[2],'utf8').trim().split('\n').map(l=>l.split(' ')),env0={...process.env,PATH:[B+'bench-v750/dll','C:/msys64/ucrt64/bin','C:/Windows/System32'].join(';')};
const run=(exe,sec,w,x)=>new Promise(r=>{const t=fs.mkdtempSync(path.join(os.tmpdir(),'b917-'));const c=spawn(exe,['-8','-p','15','-d','3','-c',x,'-G','JN70','-r','C:/NBMODES-IC8TEM/share/wsjtx','-a',t,'-t',t,B+'banco-795/gruppi/V1/'+w],{cwd:t,windowsHide:true,env:{...env0,NBM_FT8_PHASE:String(sec)}});let o='';c.stdout.on('data',d=>o+=d);c.stderr.on('data',()=>{});c.on('close',()=>{fs.rmSync(t,{recursive:true,force:true});r(o)})});
(async()=>{const P=[];for(const s of ['0.05','0.1','0.2','0.3'])for(const n of ['v910','v917c'])P.push([s,n]);const T={},q=[];for(const [s,n] of P){T[s+' '+n]=0;for(const [w,x,y] of L)q.push([s,n,w,x,y])}
await Promise.all([0,1,2].map(async()=>{while(q.length){const [s,n,w,x,y]=q.shift();const o=await run(B+'banco-888/dec-'+n+'.exe',s,w,x);if(o.split('\n').some(l=>l.replace(/[<>]/g,'').includes(' '+x+' '+y+' ')&&!/\?\s*$/.test(l)))T[s+' '+n]++;}}));
console.log('periodi',L.length);for(const k in T)console.log('secondi',k,'letti',T[k]);})();
