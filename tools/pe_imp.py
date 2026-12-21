import struct,sys
d=open(sys.argv[1],'rb').read()
pe=struct.unpack_from('<I',d,0x3c)[0]; nsec=struct.unpack_from('<H',d,pe+6)[0]; optsz=struct.unpack_from('<H',d,pe+20)[0]
o=pe+24; so=o+optsz; secs=[]
for i in range(nsec):
    vs,va,rs,rp=struct.unpack_from('<IIII',d,so+8+40*i); secs.append((va,rs,rp))
def off(rva):
    for va,rs,rp in secs:
        if rp and va<=rva<va+rs: return rva-va+rp
    raise ValueError(hex(rva))
def cstr(p): return d[p:d.index(b'\0',p)].decode('latin1')
irva=struct.unpack_from('<I',d,o+96+8)[0]; p=off(irva)
while True:
    oft,ts,fc,nm,ft=struct.unpack_from('<IIIII',d,p)
    if not nm: break
    t=off(oft or ft); fns=[]
    while True:
        e=struct.unpack_from('<I',d,t)[0]
        if not e: break
        fns.append(f"#{e&0xffff}" if e&0x80000000 else cstr(off(e)+2)); t+=4
    print(f"{cstr(off(nm))} ({len(fns)}): {', '.join(fns)}"); p+=20
