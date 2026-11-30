import re, math
def load_cty(path='/home/claude/nbm-base/cty.dat'):
    txt=open(path,errors='ignore').read(); ents=[]; pref={}; exact={}
    for blk in txt.split(';'):
        blk=blk.strip()
        if not blk: continue
        head,_,rest=blk.partition('\n') if blk.count(':')>=8 else (blk,'','')
        parts=blk.split(':')
        if len(parts)<9: continue
        name=parts[0].strip(); lat=float(parts[4]); lon=-float(parts[5])
        for t in parts[8].replace('\n','').split(','):
            t=t.strip(); t=re.sub(r'[\(\[\{<~].*','',t)
            if not t: continue
            if t.startswith('='): exact[t[1:]]=(name,lat,lon)
            else: pref[t]=(name,lat,lon)
    return pref,exact
PREF,EXACT=load_cty()
def entity(call):
    c=call.strip('<>')
    if '/' in c: c=max(c.split('/'),key=len)
    if c in EXACT: return EXACT[c]
    for n in range(len(c),0,-1):
        if c[:n] in PREF: return PREF[c[:n]]
    return None
def grid_ll(g):
    g=g.upper(); lon=(ord(g[0])-65)*20-180+int(g[2])*2+1; lat=(ord(g[1])-65)*10-90+int(g[3])+0.5; return lat,lon
def dist(a,b):
    la1,lo1=map(math.radians,a); la2,lo2=map(math.radians,b)
    d=math.acos(max(-1,min(1,math.sin(la1)*math.sin(la2)+math.cos(la1)*math.cos(la2)*math.cos(lo1-lo2))))
    return d*6371
CALLRE=re.compile(r'^(<?[A-Z0-9/]{3,11}>?)$')
STD=re.compile(r'^[A-Z0-9]{1,2}[0-9][A-Z]{1,4}$|^[0-9][A-Z][0-9][A-Z]{1,3}$')
GRID=re.compile(r'^[A-R]{2}[0-9]{2}$')
def parse(line):
    # "000000 -12  0.3 1234 ~  MSG   [?] [a1]"
    m=re.match(r'^\s*(\d+)\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+~\s+(.*)$',line)
    if not m: return None
    rest=m.group(5).rstrip()
    flags=''
    mm=re.search(r'\s{2,}(\?|a\d|\?\s+a\d)\s*$',rest)
    if mm: flags=mm.group(1); rest=rest[:mm.start()]
    return dict(snr=int(m.group(2)),dt=float(m.group(3)),f=int(m.group(4)),msg=' '.join(rest.split()),flags=flags)
def features(d):
    w=d['msg'].split(); x=[]
    snr=d['snr']; dt=d['dt']
    iscq= len(w)>0 and w[0]=='CQ'
    words=w[1:] if iscq else w
    if iscq and len(words)>=2 and not STD.match(words[0].strip('<>')) and len(words[0])<=4 and words[0].isalpha(): words=words[1:]  # CQ DX
    c1=words[0] if words else ''; c2=words[1] if len(words)>1 else ''
    last=words[-1] if words else ''
    sender= c1 if iscq else c2
    std1=bool(STD.match(c1.strip('<>'))); std2=bool(STD.match(c2.strip('<>'))) if c2 else False
    hasgrid= bool(GRID.match(last)) and last!='RR73'
    isrep= bool(re.match(r'^R?[+-]\d\d$',last)); is73= last in ('RR73','73','RRR')
    free= not (std1 and (std2 or iscq))
    e=entity(sender) if sender else None
    gd=0.0
    if e and hasgrid:
        gd=dist(grid_ll(last),(e[1],e[2]))/20000
    x=[snr/30, dt/2, min(abs(dt-0.2),3)/2, float(iscq), float(hasgrid), float(isrep), float(is73), float(free),
       float(std1), float(std2), float(e is not None), gd, float('?' in d['flags']), float('a' in d['flags']),
       float(c1.startswith('<') or c2.startswith('<')), len(sender)/10,
       sum(ch.isdigit() for ch in c1)/4, sum(ch.isdigit() for ch in c2)/4, float(len(w)==2 and not iscq),
       float(last=='R'), float(e is not None and hasgrid and gd>0.15)]
    return x
