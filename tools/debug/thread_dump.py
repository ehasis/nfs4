"""Thread dump of a running game, 32-bit or 64-bit (spec R09b T12): registers, return-address candidates on each
stack (exe symbols from the lld map of the build, other modules as module+offset) and the owners of the game's
critical sections.

    python -I tools/debug/thread_dump.py <pid> [--map build/headless-sdl/linked.map] [--stack 4096]

The map defaults to the linked.map next to the running exe, else to that of the headless build of the same bitness.

The stack scan is heuristic: every word that points into a module is listed, so stale frames show up too.
"""
import argparse, bisect, ctypes, ctypes.wintypes as W, os, re, struct, sys, time

k = ctypes.WinDLL('kernel32', use_last_error=True)
ps = ctypes.WinDLL('psapi')
k.OpenProcess.restype = W.HANDLE
k.OpenThread.restype = W.HANDLE
k.CreateToolhelp32Snapshot.restype = W.HANDLE

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATA_ORG = 0x58f000                     # original address of the first byte of nfs4_data_org
# critical sections of the game, by the original address of the pointer to them
CS_PTRS = [('g_snd_cs', 0x9ef380, True), ('g_mouse_cs', 0x5c4350, True)]


class TE(ctypes.Structure):
    _fields_ = [('dwSize', W.DWORD), ('cntUsage', W.DWORD), ('th32ThreadID', W.DWORD), ('th32OwnerProcessID', W.DWORD),
                ('tpBasePri', W.LONG), ('tpDeltaPri', W.LONG), ('dwFlags', W.DWORD)]


class FSA(ctypes.Structure):
    _fields_ = [('a', W.DWORD * 7), ('r', ctypes.c_ubyte * 80), ('c', W.DWORD)]


class CTX(ctypes.Structure):
    _fields_ = [('ContextFlags', W.DWORD), ('Dr', W.DWORD * 6), ('Fl', FSA), ('SegGs', W.DWORD), ('SegFs', W.DWORD),
                ('SegEs', W.DWORD), ('SegDs', W.DWORD), ('Edi', W.DWORD), ('Esi', W.DWORD), ('Ebx', W.DWORD),
                ('Edx', W.DWORD), ('Ecx', W.DWORD), ('Eax', W.DWORD), ('Ebp', W.DWORD), ('Eip', W.DWORD),
                ('SegCs', W.DWORD), ('EFlags', W.DWORD), ('Esp', W.DWORD), ('SegSs', W.DWORD), ('Ext', ctypes.c_ubyte * 512)]


CTX64_SIZE = 1232                       # CONTEXT of x64 (16-byte aligned)
CTX64_FLAGS = 0x100003                  # CONTEXT_AMD64 | CONTROL | INTEGER
CTX64_OFF = {'ContextFlags': 0x30, 'Rax': 0x78, 'Rcx': 0x80, 'Rdx': 0x88, 'Rbx': 0x90, 'Rsp': 0x98, 'Rbp': 0xa0,
             'Rsi': 0xa8, 'Rdi': 0xb0, 'Rip': 0xf8}


class MI(ctypes.Structure):
    _fields_ = [('base', ctypes.c_void_p), ('size', W.DWORD), ('entry', ctypes.c_void_p)]


sys.path.insert(0, os.path.join(ROOT, 'tools'))
from pe_image import map_functions as read_map  # noqa: E402  (lld's map, spec R08b D28)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('pid', type=int)
    ap.add_argument('--map', default=None)
    ap.add_argument('--stack', type=int, default=4096)
    a = ap.parse_args()
    pid = a.pid
    ph = k.OpenProcess(0x0400 | 0x0010, False, pid)        # query information, vm read
    if not ph:
        sys.exit('cannot open %d (%d)' % (pid, ctypes.get_last_error()))
    # bitness: a 32-bit process runs under WOW64; anything else on this 64-bit Python is native 64-bit
    wow = W.BOOL()
    k.IsWow64Process(W.HANDLE(ph), ctypes.byref(wow))
    is64 = ctypes.sizeof(ctypes.c_void_p) == 8 and not wow.value
    psz = 8 if is64 else 4
    hexw = '%016x' if is64 else '%08x'
    if a.map is None:
        img = ctypes.create_unicode_buffer(1024)
        n = W.DWORD(1024)
        k.QueryFullProcessImageNameW(W.HANDLE(ph), 0, img, ctypes.byref(n))
        here = os.path.join(os.path.dirname(img.value), 'linked.map')
        a.map = here if os.path.exists(here) else os.path.join(ROOT, 'build', 'headless-sdl', 'linked.map')

    def rd(addr, n):
        b = ctypes.create_string_buffer(n)
        r = ctypes.c_size_t()
        k.ReadProcessMemory(ph, ctypes.c_void_p(addr), b, n, ctypes.byref(r))
        return b.raw[:r.value]

    def rdp(addr):
        b = rd(addr, psz)
        return struct.unpack('<Q' if is64 else '<I', b)[0] if len(b) == psz else None

    # modules (the list of the process's bitness)
    arr = (ctypes.c_void_p * 1024)()
    need = W.DWORD()
    ps.EnumProcessModulesEx(W.HANDLE(ph), arr, ctypes.sizeof(arr), ctypes.byref(need), 2 if is64 else 1)
    mods = []
    for i in range(min(need.value // ctypes.sizeof(ctypes.c_void_p), 1024)):
        if not arr[i]:
            continue
        mi = MI()
        ps.GetModuleInformation(W.HANDLE(ph), ctypes.c_void_p(arr[i]), ctypes.byref(mi), ctypes.sizeof(mi))
        nm = ctypes.create_unicode_buffer(260)
        ps.GetModuleBaseNameW(W.HANDLE(ph), ctypes.c_void_p(arr[i]), nm, 260)
        mods.append((mi.base, mi.base + mi.size, nm.value))
    mods.sort()
    exe = next((m for m in mods if m[2].lower().endswith('.exe')), None) or (mods and mods[0])
    syms = read_map(a.map, 0x140000000 if is64 else 0x400000)
    saddr = [s[0] for s in syms]

    def name(v):
        for lo, hi, n in mods:
            if lo <= v < hi:
                if exe and lo == exe[0] and syms:
                    i = bisect.bisect_right(saddr, v) - 1
                    if i >= 0 and v - saddr[i] < 0x8000:
                        return '%s+%x' % (syms[i][1], v - saddr[i])
                return '%s+%x' % (n, v - lo)
        return None

    print('# modules')
    for lo, hi, n in mods:
        print('  %s-%s %s' % (hexw % lo, hexw % hi, n))

    # critical sections: the pointer word at nfs4_data_org - DATA_ORG + original; on x86-64 the pointers of the
    # block are in its mirror, nfs4_data_ptr + 2 * (original - DATA_ORG) (spec R09b D31)
    def sym(name):
        return next((s[0] for s in syms if s[1] in (name, '_' + name)), None)
    org = sym('nfs4_data_ptr') if is64 else sym('nfs4_data_org')
    print('# critical sections')
    if org is None:
        print('  (no nfs4_data_org/nfs4_data_ptr in the map)')
    for nm, orig, is_ptr in CS_PTRS:
        if org is None:
            break
        at = org + (2 if is64 else 1) * (orig - DATA_ORG)
        cs = rdp(at) if is_ptr else at
        if not cs:
            print('  %s: pointer at %s is null' % (nm, hexw % at))
            continue
        n = 40 if is64 else 24
        raw = rd(cs, n)
        if len(raw) < n:
            print('  %s: cannot read %s' % (nm, hexw % cs))
            continue
        if is64:
            dbg, lockc, rec, owner, sem, spin = struct.unpack('<QiiQQQ', raw)
        else:
            dbg, lockc, rec, owner, sem, spin = struct.unpack('<IiiIII', raw)
        print('  %s @%s: LockCount %d RecursionCount %d OwningThread %d' % (nm, hexw % cs, lockc, rec, owner))

    print('# threads', flush=True)
    # a thread is suspended only between Wow64SuspendThread and ResumeThread; a watchdog resumes it if
    # Wow64GetThreadContext does not come back, so the dump never leaves the game with a suspended thread
    import threading
    cur = {'h': None, 't': 0.0, 'tid': 0}
    stop = threading.Event()

    def watchdog():
        while not stop.wait(0.2):
            h = cur['h']
            if h is not None and time.time() - cur['t'] > 2.0:
                k.ResumeThread(h)
                sys.stderr.write('thread_dump: tid %d stuck in GetThreadContext, resumed\n' % cur['tid'])
                cur['h'] = None
    wd = threading.Thread(target=watchdog, daemon=True)
    wd.start()
    tids = []
    snap = k.CreateToolhelp32Snapshot(4, 0)
    te = TE()
    te.dwSize = ctypes.sizeof(TE)
    ok = k.Thread32First(snap, ctypes.byref(te))
    while ok:
        if te.th32OwnerProcessID == pid:
            tids.append(te.th32ThreadID)
        ok = k.Thread32Next(snap, ctypes.byref(te))
    k.CloseHandle(snap)
    for tid in tids:
        h = k.OpenThread(0x0002 | 0x0008 | 0x0010 | 0x0040, False, tid)
        if not h:
            print('tid %d: cannot open (%d)' % (tid, ctypes.get_last_error()))
            continue
        if is64:
            raw = ctypes.create_string_buffer(CTX64_SIZE + 16)
            cbuf = (ctypes.addressof(raw) + 15) & ~15
            struct.pack_into('<I', (ctypes.c_char * CTX64_SIZE).from_address(cbuf), CTX64_OFF['ContextFlags'],
                             CTX64_FLAGS)
            prev = k.SuspendThread(h)
            cur['tid'], cur['t'], cur['h'] = tid, time.time(), h
            got = k.GetThreadContext(h, ctypes.c_void_p(cbuf))
        else:
            c = CTX()
            c.ContextFlags = 0x10007
            prev = k.Wow64SuspendThread(h)
            cur['tid'], cur['t'], cur['h'] = tid, time.time(), h
            got = k.Wow64GetThreadContext(h, ctypes.byref(c))
        if cur['h'] is not None:
            cur['h'] = None
            k.ResumeThread(h)
        k.CloseHandle(h)
        if not got:
            print('tid %d: no context (suspend count was %d)' % (tid, prev), flush=True)
            continue
        if is64:
            buf = bytes((ctypes.c_char * CTX64_SIZE).from_address(cbuf))
            r = dict((nm, struct.unpack_from('<Q', buf, off)[0]) for nm, off in CTX64_OFF.items() if nm != 'ContextFlags')
            ip, sp = r['Rip'], r['Rsp']
            regs = ' '.join('%s=%016x' % (nm.lower(), r[nm]) for nm in ('Rbp', 'Rax', 'Rcx', 'Rdx', 'Rbx', 'Rsi', 'Rdi'))
            print('tid %d rip=%016x <%s> rsp=%016x %s%s' % (tid, ip, name(ip) or '?', sp, regs,
                                                         ' (suspend count was %d)' % prev if prev else ''), flush=True)
        else:
            sp = c.Esp
            print('tid %d eip=%08x <%s> esp=%08x ebp=%08x eax=%08x ecx=%08x edx=%08x ebx=%08x esi=%08x edi=%08x%s' % (
                tid, c.Eip, name(c.Eip) or '?', c.Esp, c.Ebp, c.Eax, c.Ecx, c.Edx, c.Ebx, c.Esi, c.Edi,
                ' (suspend count was %d)' % prev if prev else ''), flush=True)
        st = rd(sp, a.stack)
        for i in range(0, len(st) - psz + 1, psz):
            w = struct.unpack_from('<Q' if is64 else '<I', st, i)[0]
            n = name(w)
            if n:
                print('   +%04x %s %s' % (i, hexw % w, n))
    stop.set()


if __name__ == '__main__':
    main()
