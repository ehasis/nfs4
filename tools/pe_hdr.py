import struct,sys,time
d=open(sys.argv[1],'rb').read()
pe=struct.unpack_from('<I',d,0x3c)[0]
mach,nsec,ts,_,_,optsz,ch=struct.unpack_from('<HHIIIHH',d,pe+4)
o=pe+24
magic,=struct.unpack_from('<H',d,o)
ep,=struct.unpack_from('<I',d,o+16); ib,=struct.unpack_from('<I',d,o+28)
salign,falign=struct.unpack_from('<II',d,o+32)
lmaj,lmin=d[o+2],d[o+3]
osmaj,=struct.unpack_from('<H',d,o+40)
sizeimg,sizehdr,cks,subsys,dllch=struct.unpack_from('<IIIHH',d,o+56)
print(f"filesize={len(d)} machine={mach:#x} nsec={nsec} timestamp={ts:#x} ({time.strftime('%Y-%m-%d %H:%M:%S',time.gmtime(ts))} UTC) chars={ch:#x}")
print(f"linker={lmaj}.{lmin} EP={ep:#x} (VA {ib+ep:#x}) imagebase={ib:#x} salign={salign:#x} falign={falign:#x} SizeOfImage={sizeimg:#x} subsys={subsys} dllchars={dllch:#x} os={osmaj}")
nrva,=struct.unpack_from('<I',d,o+92)
names=['export','import','resource','exception','security','reloc','debug','arch','gp','tls','loadcfg','bound','iat','delay','clr','res']
for i in range(nrva):
    r,s=struct.unpack_from('<II',d,o+96+8*i)
    if r or s: print(f"  dir {names[i]}: rva={r:#x} size={s:#x}")
so=o+optsz
for i in range(nsec):
    n=d[so:so+8].rstrip(b'\0').decode('latin1')
    vs,va,rs,rp=struct.unpack_from('<IIII',d,so+8); c,=struct.unpack_from('<I',d,so+36)
    flag='  <-- beyond EOF' if rs and rp+rs>len(d) else ''
    print(f"  {n:8} VA={va:#08x} VSize={vs:#08x} RawPtr={rp:#08x} RawSize={rs:#08x} chars={c:#010x}{flag}")
    so+=40
