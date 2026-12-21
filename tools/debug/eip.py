import ctypes, ctypes.wintypes as W, sys, struct
k=ctypes.WinDLL('kernel32',use_last_error=True)
pid=int(sys.argv[1])
TH32CS_SNAPTHREAD=4
class TE(ctypes.Structure):
    _fields_=[('dwSize',W.DWORD),('cntUsage',W.DWORD),('th32ThreadID',W.DWORD),('th32OwnerProcessID',W.DWORD),('tpBasePri',W.LONG),('tpDeltaPri',W.LONG),('dwFlags',W.DWORD)]
class FSA(ctypes.Structure):
    _fields_=[('a',W.DWORD*7),('r',ctypes.c_ubyte*80),('c',W.DWORD)]
class CTX(ctypes.Structure):
    _fields_=[('ContextFlags',W.DWORD),('Dr',W.DWORD*6),('Fl',FSA),('SegGs',W.DWORD),('SegFs',W.DWORD),('SegEs',W.DWORD),('SegDs',W.DWORD),
              ('Edi',W.DWORD),('Esi',W.DWORD),('Ebx',W.DWORD),('Edx',W.DWORD),('Ecx',W.DWORD),('Eax',W.DWORD),('Ebp',W.DWORD),('Eip',W.DWORD),('SegCs',W.DWORD),('EFlags',W.DWORD),('Esp',W.DWORD),('SegSs',W.DWORD),('Ext',ctypes.c_ubyte*512)]
k.CreateToolhelp32Snapshot.restype=W.HANDLE
k.OpenThread.restype=W.HANDLE
k.OpenProcess.restype=W.HANDLE
snap=k.CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0)
te=TE(); te.dwSize=ctypes.sizeof(TE)
ph=k.OpenProcess(0x10|0x400,False,pid)
def rd(a,n):
    b=ctypes.create_string_buffer(n); r=ctypes.c_size_t()
    k.ReadProcessMemory(ph,ctypes.c_void_p(a),b,n,ctypes.byref(r)); return b.raw[:r.value]
ok=k.Thread32First(snap,ctypes.byref(te))
while ok:
    if te.th32OwnerProcessID==pid and (len(sys.argv)<3 or int(sys.argv[2])==0 or te.th32ThreadID==int(sys.argv[2])):
        h=k.OpenThread(0x0002|0x0008|0x0010|0x0040,False,te.th32ThreadID)
        k.Wow64SuspendThread(h)
        c=CTX(); c.ContextFlags=0x10007
        k.Wow64GetThreadContext(h,ctypes.byref(c))
        st=rd(c.Esp,int(sys.argv[3]) if len(sys.argv)>3 else 256)
        words=[struct.unpack_from('<I',st,i)[0] for i in range(0,len(st),4)]
        cand=[hex(w) for w in words if 0x401000<=w<0x590000 or 0x10000000<=w<0x10200000]
        print(f"tid {te.th32ThreadID} eip={c.Eip:#x} esp={c.Esp:#x} ebp={c.Ebp:#x} eax={c.Eax:#x} ecx={c.Ecx:#x} edx={c.Edx:#x} ebx={c.Ebx:#x}")
        print("   stack code ptrs:", ' '.join(cand[:60]))
        k.ResumeThread(h); k.CloseHandle(h)
    ok=k.Thread32Next(snap,ctypes.byref(te))
