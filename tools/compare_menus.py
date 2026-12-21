"""Compares the .mnu files of two installations (button by button, with the texts of each one's text.ENG).

Usage: python -I tools/compare_menus.py <game folder A> <game folder B>
E.g.: A = Road Challenge (the 1999 menus), B = High Stakes with the Modern Patch."""
import sys,os,struct,difflib,re
sys.stdout.reconfigure(encoding="utf-8")
R,H=sys.argv[1],sys.argv[2]
def texts(p):
    d=open(p,'rb').read(); n=struct.unpack_from('<I',d,0)[0]//4; out=[]
    for i in range(n):
        o=struct.unpack_from('<I',d,i*4)[0]; out.append(d[o:d.index(b'\0',o)].decode('latin1'))
    return out
TR=texts(os.path.join(R,'Data/Text/text.ENG')); TH=texts(os.path.join(H,'Data/Text/TEXT.ENG'))
def parse(p):
    secs=[];cur=None
    for ln in open(p,'rb').read().decode('latin1').splitlines():
        ln=ln.strip()
        if not ln or ln.startswith(';') or ln.startswith('//'): continue
        m=re.match(r'\[(.*)\]$',ln)
        if m: cur=[m.group(1).lower(),{}]; secs.append(cur); continue
        if '=' in ln and cur is not None:
            k,v=ln.split('=',1); cur[1][k.strip().lower()]=v.strip()
        elif cur is not None: cur[1].setdefault('_raw',[]).append(ln)
    return secs
def lab(v,T):
    m=re.match(r'kEnum(\d+)$',v or '')
    if m:
        i=int(m.group(1)); return '%s "%s"'%(v,T[i] if i<len(T) else '?')
    return repr(v)
def sig(s,T):
    t,f=s; parts=[t]
    for k in ('codelink','text','nextmenu','buttontype','name','file'):
        if k in f: parts.append('%s=%s'%(k,lab(f[k],T) if k=='text' else f[k]))
    return ' '.join(parts)
def fdiff(a,b):
    ks=list(a[1]); ks+= [k for k in b[1] if k not in a[1]]
    return ['    %s: %s -> %s'%(k,a[1].get(k,'(nada)'),b[1].get(k,'(nada)')) for k in ks if a[1].get(k)!=b[1].get(k)]
def find(d,name):
    for f in os.listdir(d):
        if f.lower()==name.lower(): return os.path.join(d,f)
rm=os.path.join(R,'Data/Menus'); hm=os.path.join(H,'Data/Menus')
for f in sorted(os.listdir(rm),key=str.lower):
    hp=find(hm,f)
    if not hp or open(hp,'rb').read()==open(os.path.join(rm,f),'rb').read(): continue
    a=parse(os.path.join(rm,f)); b=parse(hp)
    print('='*70); print('%s  (A %d sections, B %d)'%(f,len(a),len(b)))
    sa=[sig(s,TR) for s in a]; sb=[sig(s,TH) for s in b]
    sm=difflib.SequenceMatcher(None,sa,sb,autojunk=False)
    for op,i1,i2,j1,j2 in sm.get_opcodes():
        if op=='equal':
            for i,j in zip(range(i1,i2),range(j1,j2)):
                fd=fdiff(a[i],b[j])
                if fd: print('  ~ [%d->%d] %s'%(i,j,sa[i])); print('\n'.join(fd))
            continue
        if op=='replace' and i2-i1==j2-j1:
            for i,j in zip(range(i1,i2),range(j1,j2)):
                print('  ~ [%d->%d] A: %s\n             B: %s'%(i,j,sa[i],sb[j])); print('\n'.join(fdiff(a[i],b[j])))
            continue
        for i in range(i1,i2): print('  - A[%d] %s  %s'%(i,sa[i],{k:v for k,v in a[i][1].items() if k in('x','y','ypos','enablefordemo','mainonly','postonly')}))
        for j in range(j1,j2): print('  + B[%d] %s  %s'%(j,sb[j],{k:v for k,v in b[j][1].items() if k in('x','y','ypos','enablefordemo','mainonly','postonly')}))
