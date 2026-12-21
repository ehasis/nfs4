"""Check whether Windows accepts an exe: CreateProcess with CREATE_SUSPENDED (no code of the exe runs), print
the error if the loader refuses it, otherwise terminate the suspended process at once.
usage: python -I tools/debug/try_load.py <exe> [workdir]"""
import ctypes
import ctypes.wintypes as W
import os
import sys

k = ctypes.WinDLL('kernel32', use_last_error=True)


class SI(ctypes.Structure):
    _fields_ = [('cb', W.DWORD), ('r', W.LPWSTR), ('d', W.LPWSTR), ('t', W.LPWSTR)] + \
               [(f'x{i}', W.DWORD) for i in range(8)] + [('w', W.WORD), ('c', W.WORD), ('p', ctypes.c_void_p),
                                                       ('i', W.HANDLE), ('o', W.HANDLE), ('e', W.HANDLE)]


class PI(ctypes.Structure):
    _fields_ = [('hp', W.HANDLE), ('ht', W.HANDLE), ('pid', W.DWORD), ('tid', W.DWORD)]


exe = os.path.abspath(sys.argv[1])
wd = sys.argv[2] if len(sys.argv) > 2 else os.path.dirname(exe)
si, pi = SI(), PI()
si.cb = ctypes.sizeof(si)
ok = k.CreateProcessW(exe, None, None, None, False, 4, None, wd, ctypes.byref(si), ctypes.byref(pi))
if not ok:
    e = ctypes.get_last_error()
    buf = ctypes.create_unicode_buffer(512)
    k.FormatMessageW(0x1000, None, e, 0, buf, 512, None)
    print(f'CreateProcess failed: error {e}: {buf.value.strip()}')
    sys.exit(1)
print(f'loader accepted the image (pid {pi.pid}, suspended); terminating it')
k.TerminateProcess(pi.hp, 0)
k.CloseHandle(pi.ht)
k.CloseHandle(pi.hp)
