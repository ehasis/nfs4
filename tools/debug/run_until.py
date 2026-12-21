"""Run an exe under a minimal debugger until it reaches an address (an int3 is written there while the process
is suspended), then terminate it. Reports: reached / exit code / first-chance exceptions / debug strings.
Used to check the startup of the static build without running the game: break at main_ of the OW part.
usage: python -I tools/debug/run_until.py <exe> <hexaddr> [workdir] [--dlls] [--vmap lo hi] [--reserve lo hi]
                                          [--dump hexaddr ...]
  --vmap: memory map of lo..hi (hex) when the address is reached
  --reserve: reserve lo..hi (hex) without access before the process runs (made for the poison build of stage 3d,
             gone with spec R07)
  --dlls: list the DLLs as they load (base address and path)
  --dump: dwords to print when the address is reached (e.g. runtime pointers set by the startup)"""
import ctypes
import ctypes.wintypes as W
import os
import sys

k = ctypes.WinDLL('kernel32', use_last_error=True)
DEBUG_ONLY_THIS_PROCESS, CREATE_SUSPENDED = 2, 4


class SI(ctypes.Structure):
    _fields_ = [('cb', W.DWORD), ('r', W.LPWSTR), ('d', W.LPWSTR), ('t', W.LPWSTR)] + \
               [(f'x{i}', W.DWORD) for i in range(8)] + [('w', W.WORD), ('c', W.WORD), ('p', ctypes.c_void_p),
                                                       ('i', W.HANDLE), ('o', W.HANDLE), ('e', W.HANDLE)]


class PI(ctypes.Structure):
    _fields_ = [('hp', W.HANDLE), ('ht', W.HANDLE), ('pid', W.DWORD), ('tid', W.DWORD)]


class DE(ctypes.Structure):   # DEBUG_EVENT of a 64-bit debugger (the union is 8-aligned, pointers are 8 bytes)
    _fields_ = [('code', W.DWORD), ('pid', W.DWORD), ('tid', W.DWORD), ('pad', W.DWORD), ('u', ctypes.c_ubyte * 176)]


def u32(ev, off):
    return int.from_bytes(bytes(ev.u[off:off + 4]), 'little')


def u64(ev, off):
    return int.from_bytes(bytes(ev.u[off:off + 8]), 'little')


class MBI(ctypes.Structure):   # MEMORY_BASIC_INFORMATION64 (a 64-bit debugger querying a WOW64 process)
    _fields_ = [('base', ctypes.c_uint64), ('abase', ctypes.c_uint64), ('aprot', W.DWORD), ('a1', W.DWORD),
                ('size', ctypes.c_uint64), ('state', W.DWORD), ('prot', W.DWORD), ('type', W.DWORD), ('a2', W.DWORD)]


def vmap(hp, lo, hi):
    """the memory map of lo..hi (state, type, protection, allocation base)"""
    k.VirtualQueryEx.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t]
    a = lo
    while a < hi:
        m = MBI()
        if not k.VirtualQueryEx(hp, ctypes.c_void_p(a), ctypes.byref(m), ctypes.sizeof(m)):
            print(f'  {a:#010x}: VirtualQueryEx failed {ctypes.get_last_error()}')
            return
        st = {0x1000: 'commit', 0x2000: 'reserve', 0x10000: 'free'}.get(m.state, hex(m.state))
        ty = {0x1000000: 'image', 0x40000: 'mapped', 0x20000: 'private'}.get(m.type, '')
        print(f'  {m.base:#010x}-{m.base + m.size:#010x} {st:8} {ty:8} prot={m.prot:#x} alloc={m.abase:#x}')
        a = m.base + m.size


args = sys.argv[1:]
show_dlls = '--dlls' in args
args = [a for a in args if a != '--dlls']
vmap_range = None
if '--vmap' in args:            # --vmap lo hi: memory map of lo..hi when the address is reached
    i = args.index('--vmap')
    vmap_range = (int(args[i + 1], 16), int(args[i + 2], 16))
    args = args[:i] + args[i + 3:]
reserve_range = None
if '--reserve' in args:         # --reserve lo hi: reserved without access before the process runs (poison build)
    i = args.index('--reserve')
    reserve_range = (int(args[i + 1], 16), int(args[i + 2], 16))
    args = args[:i] + args[i + 3:]
dumps = []
if '--dump' in args:
    i = args.index('--dump')
    dumps = [int(x, 16) for x in args[i + 1:]]
    args = args[:i]
exe = os.path.abspath(args[0])
target = int(args[1], 16)
wd = args[2] if len(args) > 2 else os.path.dirname(exe)
si, pi = SI(), PI()
si.cb = ctypes.sizeof(si)
if not k.CreateProcessW(exe, None, None, None, False, DEBUG_ONLY_THIS_PROCESS | CREATE_SUSPENDED, None, wd,
                        ctypes.byref(si), ctypes.byref(pi)):
    sys.exit(f'CreateProcess failed: {ctypes.get_last_error()}')
if reserve_range:
    k.VirtualAllocEx.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_size_t, W.DWORD, W.DWORD]
    k.VirtualAllocEx.restype = ctypes.c_void_p
    lo, hi = reserve_range
    if not k.VirtualAllocEx(pi.hp, ctypes.c_void_p(lo), hi - lo, 0x2000, 0x01):    # MEM_RESERVE, PAGE_NOACCESS
        k.TerminateProcess(pi.hp, 1)
        sys.exit(f'could not reserve {lo:#x}-{hi:#x}: {ctypes.get_last_error()}')
    print(f'reserved {lo:#x}-{hi:#x} without access')
orig = ctypes.c_ubyte()
n = ctypes.c_size_t()
k.ReadProcessMemory(pi.hp, ctypes.c_void_p(target), ctypes.byref(orig), 1, ctypes.byref(n))
cc = ctypes.c_ubyte(0xcc)
if not k.WriteProcessMemory(pi.hp, ctypes.c_void_p(target), ctypes.byref(cc), 1, ctypes.byref(n)):
    sys.exit(f'WriteProcessMemory failed: {ctypes.get_last_error()}')
k.ResumeThread(pi.ht)
ev = DE()
while True:
    if not k.WaitForDebugEvent(ctypes.byref(ev), 30000):
        print('timeout (30 s) without reaching the address; terminating')
        k.TerminateProcess(pi.hp, 1)
        break
    cont = 0x00010002   # DBG_CONTINUE
    if ev.code == 1:    # EXCEPTION
        # EXCEPTION_RECORD: code +0, flags +4, record +8, address +16, nparams +24, info +32 (15 x 8); first +152
        exc, addr, first = u32(ev, 0), u64(ev, 16), u32(ev, 152)
        if exc in (0x80000003, 0x4000001f):   # breakpoint / WOW64 breakpoint
            if addr == target:
                print(f'reached 0x{target:x}: startup OK; terminating')
                for da in dumps:
                    v = ctypes.c_uint32()
                    k.ReadProcessMemory(pi.hp, ctypes.c_void_p(da), ctypes.byref(v), 4, ctypes.byref(n))
                    print(f'  [0x{da:x}] = 0x{v.value:08x}')
                if vmap_range:
                    vmap(pi.hp, *vmap_range)
                k.TerminateProcess(pi.hp, 0)
                break
            print(f'loader breakpoint at 0x{addr:x}' + (' (64-bit ntdll)' if exc == 0x80000003 else ' (32-bit ntdll: static imports resolved)'))
        else:
            np = u32(ev, 24)
            info = ' '.join(f'{u64(ev, 32 + 8 * i):#x}' for i in range(min(np, 3)))
            print(f'exception 0x{exc:08x} at 0x{addr:08x} ({"first" if first else "second"} chance) info [{info}]'
                  + (' (0=read 1=write 8=execute)' if exc == 0xc0000005 else ''))
            cont = 0x80010001   # DBG_EXCEPTION_NOT_HANDLED
    elif ev.code == 5:   # EXIT_PROCESS
        print(f'process exited with code {u32(ev, 0)} (0x{u32(ev, 0):08x}) before reaching 0x{target:x}')
        break
    elif ev.code == 8:   # OUTPUT_DEBUG_STRING
        ptr, uni, ln = u64(ev, 0), u32(ev, 8) & 0xffff, (u32(ev, 8) >> 16) & 0xffff
        buf = ctypes.create_string_buffer(ln * (2 if uni else 1))
        k.ReadProcessMemory(pi.hp, ctypes.c_void_p(ptr), buf, len(buf), ctypes.byref(n))
        s = buf.raw.decode('utf-16-le' if uni else 'mbcs', 'replace').rstrip('\0')
        print('debug string:', s.rstrip())
    elif ev.code == 6:   # LOAD_DLL: hFile at 0, lpBaseOfDll at 8 (64-bit layout)
        hf, base = u64(ev, 0), u64(ev, 8)
        if show_dlls:
            pbuf = ctypes.create_unicode_buffer(520)
            k.GetFinalPathNameByHandleW(ctypes.c_void_p(hf), pbuf, 520, 0)
            print(f'dll 0x{base:08x} {pbuf.value}')
        if hf:
            k.CloseHandle(ctypes.c_void_p(hf))
    k.ContinueDebugEvent(ev.pid, ev.tid, cont)
k.CloseHandle(pi.ht)
k.CloseHandle(pi.hp)
