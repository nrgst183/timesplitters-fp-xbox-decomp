"""How many heavy jobs run at once. The other tools ask here before they compile or test.

check.py compiles four files at a time and difftest.py runs one test per process, so by default nothing has to wait. If you share one computer
between several checkouts, this is the place to add a lock: take() is held until the process ends, gate() for one block. `kind` is one of
"check", "verify", "test" and "many".
"""
import contextlib

def first(paths):
    """called with the files that are about to be compiled, before a place is asked for"""

def take(kind):
    pass

@contextlib.contextmanager
def gate(kind):
    yield
