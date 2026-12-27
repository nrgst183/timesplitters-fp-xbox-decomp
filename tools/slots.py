"""How many heavy jobs run at once. The other tools ask here before they compile or test.

check.py compiles four files at a time and difftest.py runs one test per process, so by default nothing has to wait. If you share one computer
between several checkouts, this is the place to add a lock: take() is held until the process ends, gate() for one block. `kind` is one of
"check", "verify", "test" and "many".

heavy() is different: linkaudit.py needs 4 to 6 GB of memory, so only one such job runs at a time on a computer, in whatever checkout, and only with enough
memory free: 8 GB, or as many as DECOMP_FREE_GB says. Windows only, like the compiler; elsewhere nothing waits.
"""
import contextlib, ctypes, os, sys, time

NAME = "Local\\decomp."; KEEP = []
K = ctypes.WinDLL("kernel32", use_last_error=True) if os.name == "nt" else None
if K:
    H = ctypes.c_void_p; K.CreateMutexW.restype = H; K.CreateMutexW.argtypes = (H, ctypes.c_int, ctypes.c_wchar_p); K.WaitForSingleObject.argtypes = (H, ctypes.c_uint32)
    K.ReleaseMutex.argtypes = K.CloseHandle.argtypes = (H,)

def first(paths):
    """called with the files that are about to be compiled, before a place is asked for"""

def take(kind):
    pass

@contextlib.contextmanager
def gate(kind):
    yield

def free_memory():
    """physical memory that is free, in bytes"""
    class M(ctypes.Structure): _fields_ = [("n", ctypes.c_uint32), ("load", ctypes.c_uint32)] + [(x, ctypes.c_uint64) for x in ("total", "free", "tp", "fp", "tv", "fv", "fe")]
    m = M(); m.n = ctypes.sizeof(M); K.GlobalMemoryStatusEx(ctypes.byref(m)); return m.free

def lock(name, wait):
    """the handle of the lock, or None. Windows frees it when the process ends, however it ends; a lock whose owner died (0x80) is ours as well"""
    h = K.CreateMutexW(None, 0, NAME + name)
    if K.WaitForSingleObject(h, wait) in (0, 0x80): return h
    K.CloseHandle(h)

def unlock(h):
    K.ReleaseMutex(h); K.CloseHandle(h)

def heavy(minutes=25, need=None, name="bigmem"):
    """before a job that needs several GB: waits for the others and for free memory, and holds the lock until the process ends. After `minutes` it gives up with exit code 2"""
    if not K: return
    need = int(float(os.environ.get("DECOMP_FREE_GB", "8")) * (1 << 30)) if need is None else need; t = time.time(); h = None
    while not h or free_memory() < need:
        h = h or lock(name, 500)
        if time.time() - t > 60 * minutes:
            print("INCOMPLETE: " + (f"less than {need / (1 << 30):.0f} GB of memory free" if h else "another job that needs much memory runs") + f" for {minutes} minutes; not started", file=sys.stderr, flush=True)
            if h: unlock(h)
            sys.exit(2)
        if not h or free_memory() < need: time.sleep(.5)
    KEEP.append(h)

# check.py can ask a book of attempts before it compiles. There is none here
def asks(): return False
def nameless(path): return False
def bare(paths): pass
def standing(rows): pass
