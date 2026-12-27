"""What the other tools ask about the list of functions: which addresses belong to FESL, and where the names of the SDK's functions are. The figures of the project are counted by progress.py.
"""
import csv, os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check as C

THIRD = [(0x3A9CB0, 0x3C837C, "FESL 1.4")]
FESL = "src/fesl/"                          # what is written of FESL stands there and nowhere else; it is never in the figures of the game

def library():
    """libcheck.py's list of the SDK functions in the executable; made when it is missing or older than the executable or the tool"""
    p = C.j("build", "lib_symbols.txt"); needs = (C.j("orig", "default.xbe"), C.j("tools", "libcheck.py"))
    if not os.path.exists(p) or os.path.getmtime(p) < max(map(os.path.getmtime, needs)):
        r = subprocess.run([sys.executable, "-I", "-B", C.j("tools", "libcheck.py")], capture_output=True, text=True)
        if r.returncode or not os.path.exists(p):
            sys.exit("INCOMPLETE: tools/libcheck.py failed: " + (r.stderr or r.stdout)[-300:])
    return p

def universe():
    """{address: (size, kind)} of every known function; kind is game, library or third (FESL)"""
    with open(C.j("config", "functions.csv"), encoding="utf-8", newline="") as f:
        return {int(r["address"], 16): (int(r["size"]), {"fesl": "third"}.get(r["kind"], r["kind"])) for r in csv.DictReader(f) if r["size"] and r["kind"] in ("game", "library", "fesl")}
