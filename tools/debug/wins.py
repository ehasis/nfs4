import ctypes, ctypes.wintypes as W, sys
u=ctypes.WinDLL('user32'); pid=int(sys.argv[1]); res=[]
def cb(h,l):
    p=W.DWORD(); u.GetWindowThreadProcessId(h,ctypes.byref(p))
    if p.value==pid:
        t=ctypes.create_unicode_buffer(256); u.GetWindowTextW(h,t,256)
        c=ctypes.create_unicode_buffer(256); u.GetClassNameW(h,c,256)
        r=W.RECT(); u.GetWindowRect(h,ctypes.byref(r))
        res.append((h,t.value,c.value,u.IsWindowVisible(h),(r.left,r.top,r.right,r.bottom)))
    return True
u.EnumWindows(ctypes.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)(cb),0)
for x in res: print(x)
print('foreground', u.GetForegroundWindow())
