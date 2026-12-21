import ctypes, ctypes.wintypes as W, sys
k=ctypes.WinDLL('kernel32'); ps=ctypes.WinDLL('psapi')
k.OpenProcess.restype=W.HANDLE
ph=k.OpenProcess(0x410,False,int(sys.argv[1]))
arr=(ctypes.c_void_p*1024)(); need=W.DWORD()
ps.EnumProcessModulesEx(W.HANDLE(ph),arr,ctypes.sizeof(arr),ctypes.byref(need),1)
class MI(ctypes.Structure): _fields_=[('base',ctypes.c_void_p),('size',W.DWORD),('entry',ctypes.c_void_p)]
addrs=[int(a,16) for a in sys.argv[2:]]
for i in range(need.value//8):
    m=arr[i]; 
    if not m: continue
    mi=MI(); ps.GetModuleInformation(W.HANDLE(ph),ctypes.c_void_p(m),ctypes.byref(mi),ctypes.sizeof(mi))
    nm=ctypes.create_unicode_buffer(260); ps.GetModuleBaseNameW(W.HANDLE(ph),ctypes.c_void_p(m),nm,260)
    for a in addrs:
        if mi.base<=a<mi.base+mi.size: print(hex(a),nm.value,hex(a-mi.base))
