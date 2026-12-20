import ctypes,time,sys
# keys.py t:+key t:-key ... : press (+) / release (-) at t seconds.
x=ctypes.CDLL('libX11.so.6'); t=ctypes.CDLL('libXtst.so.6')
x.XOpenDisplay.restype=ctypes.c_void_p
d=ctypes.c_void_p(x.XOpenDisplay(None))
x.XStringToKeysym.restype=ctypes.c_ulong
def code(k): return x.XKeysymToKeycode(d,ctypes.c_ulong(x.XStringToKeysym(k.encode())))
start=time.time()
for ev in sys.argv[1:]:
    at,k=ev.split(':'); at=float(at)
    while time.time()-start<at: time.sleep(0.01)
    t.XTestFakeKeyEvent(d,code(k[1:]),k[0]=='+',0); x.XFlush(d)
time.sleep(30)
