import ctypes, ctypes.wintypes as W, sys, time
u=ctypes.WinDLL('user32'); k=ctypes.WinDLL('kernel32')
fg=u.GetForegroundWindow()
t=ctypes.create_unicode_buffer(256); u.GetWindowTextW(fg,t,256)
p=W.DWORD(); u.GetWindowThreadProcessId(fg,ctypes.byref(p))
print('current fg:',fg,repr(t.value),'pid',p.value)
if len(sys.argv)>1:
    h=int(sys.argv[1])
    u.keybd_event(0x12,0,0,0); u.keybd_event(0x12,0,2,0)   # ALT tap lifts the foreground lock
    print('SetForegroundWindow ->',u.SetForegroundWindow(h))
    time.sleep(1)
    print('fg now',u.GetForegroundWindow())
