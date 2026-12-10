// risolve i conflitti tenendo entrambe le parti (prima HEAD, poi l'altra);
// solo nei .md toglie dalla seconda parte le righe gia' presenti nella prima
const fs = require("fs");
for (const f of process.argv.slice(2)) {
  let s = fs.readFileSync(f, "utf8"), n = 0;
  s = s.replace(/<<<<<<< [^\n]*\n([\s\S]*?)(?:\|\|\|\|\|\|\| [^\n]*\n[\s\S]*?)?=======\n([\s\S]*?)>>>>>>> [^\n]*\n/g, (m, a, b) => {
    n++;
    if (!f.endsWith(".md")) return a + b;
    const la = a.split("\n");
    return a + b.split("\n").filter(l => l.trim() === "" || !la.includes(l)).join("\n");
  });
  if (/^(<<<<<<<|>>>>>>>) /m.test(s)) throw new Error("restano marcatori in " + f);
  fs.writeFileSync(f, s);
  console.log(f, n, "blocchi");
}
