# etichette per zona: la zona si decodifica (1) o no (0), con ZAP+NB2 accesi
import subprocess,csv,sys,os
B='/home/claude/nbm-base/build/nbm_msk144_bench'
out=open(sys.argv[2],'w')
for r in csv.reader(open(sys.argv[1])):
    f,t0,t1=r[0],float(r[1]),float(r[2])
    o=subprocess.run([B,f,'1','1',f'{max(0,t0-0.1):.3f}',f'{min(30,t1+0.1):.3f}'],capture_output=True,text=True).stdout
    out.write(','.join(r)+','+('1' if 'W9XYZ' in o else '0')+'\n'); out.flush()
