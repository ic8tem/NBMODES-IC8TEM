// sceglie le stringhe da tradurre (le piu' corte prima) fino al 90% delle voci NBMODES, le divide in blocchi
const fs=require('fs'),T=require('./tslib');
const D=(process.argv[2]||'translations')+'/'; // cartella translations; upstream_it.ts = git show ab7d2ff90:translations/wsjtx_it.ts
const up=new Set();for(const c of T.parse(fs.readFileSync('upstream_it.ts','utf8')))for(const m of c.msgs)up.add(m.source);
const it=T.parse(fs.readFileSync(D+'wsjtx_it.ts','utf8'));
const cs=T.parse(fs.readFileSync(D+'wsjtx_cs.ts','utf8'));const csDone=new Set();
for(const c of cs)for(const m of c.msgs)if(T.active(m)&&T.done(m))csDone.add(T.key(c.ctx,m));
const occ=new Map(),itTr=new Map();let total=0,already=0;
for(const c of it)for(const m of c.msgs)if(T.active(m)&&!up.has(m.source)){total++;
 if(csDone.has(T.key(c.ctx,m))){already++;continue}
 if(m.numerus)continue;
 occ.set(m.source,(occ.get(m.source)||0)+1);if(m.trans&&!itTr.has(m.source))itTr.set(m.source,m.trans);}
const list=[...occ.keys()].sort((a,b)=>a.length-b.length);
const goal=Math.ceil(0.90*total);let cov=already,sel=[],ch=0;
for(const s of list){if(cov>=goal)break;sel.push(s);cov+=occ.get(s);ch+=s.length;}
console.log('totale',total,'gia',already,'scelte',sel.length,'copertura',cov,(100*cov/total).toFixed(1)+'%','caratteri',ch,'maxlen',sel[sel.length-1].length,'restano',list.length-sel.length);
// blocchi di circa 12000 caratteri
const items=sel.map((s,i)=>({id:i,en:s,it:itTr.get(s)||''}));
fs.writeFileSync('scelte.json',JSON.stringify(items));
let blocks=[],cur=[],cc=0;for(const x of items){cur.push(x);cc+=x.en.length;if(cc>9000){blocks.push(cur);cur=[];cc=0}}if(cur.length)blocks.push(cur);
fs.mkdirSync('blocchi',{recursive:true});blocks.forEach((b,i)=>fs.writeFileSync(`blocchi/b${String(i+1).padStart(2,'0')}.json`,JSON.stringify(b,null,0).replace(/\},\{/g,'},\n{')));
console.log('blocchi',blocks.length,blocks.map(b=>b.length).join(' '));
