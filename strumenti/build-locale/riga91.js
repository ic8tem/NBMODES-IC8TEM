const fs=require("fs"),f=process.argv[2];let s=fs.readFileSync(f,"utf8");
s=s.replace(/<<<<<<< HEAD\r?\n([\s\S]*?)=======\r?\n([\s\S]*?)>>>>>>> [^\n]*\n/g,(m,a,b)=>{
 const keep=a.split(/(?<=\n)/).filter(l=>!l.startsWith("| 91 |"));return b+keep.join("");});
fs.writeFileSync(f,s);
