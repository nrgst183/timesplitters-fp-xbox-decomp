"""Is the SDK that config/local.json names ("xdk") the one of this project? Compared with config/sdk.csv: compiler, linker, imagebld with its cklibver.dll, all headers together, the libraries of the link.
XDK 5849.15, unmodified (docs/SETUP.md): the hashes are those of the files as the installer holds them. link.py links with nothing else; libcheck.py writes down for which SDK it made the names of the libraries, and linkaudit.py takes no others.

usage: python tools/sdk.py      what does not fit; exit code 1 then"""
import csv, hashlib, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); j = lambda *a: os.path.join(ROOT, *a); NAME = "5849.15"; MADE = "lib_symbols.sdk"
def table(p=None): return {r["file"]: r["sha256"] for r in csv.DictReader(open(p or j("config", "sdk.csv"), encoding="utf-8", newline=""))}
def digest(p): return hashlib.sha256(open(p, "rb").read()).hexdigest() if os.path.exists(p) else "missing"
def headers(folder):
    """one hash over all headers: names and contents"""
    h = hashlib.sha256(); d = os.path.join(folder, "include")
    for p in sorted(os.path.join(dp, f) for dp, _, fs in os.walk(d) for f in fs): h.update(os.path.relpath(p, d).replace(os.sep, "/").lower().encode() + b"\0" + hashlib.sha256(open(p, "rb").read()).digest())
    return h.hexdigest()
def odd(folder, want=None):
    """[the files that are not as config/sdk.csv says]"""
    return [f for f, x in sorted((want or table()).items()) if (headers(folder) if f == "include" else digest(os.path.join(folder, *f.split("/")))) != x]
def folder(): return json.load(open(j("config", "local.json"), encoding="utf-8"))["xdk"]
def made_for():
    """for which SDK build/lib_symbols.txt was made, as libcheck.py wrote it down; "unknown" without a word of it"""
    p = j("build", MADE); return open(p).read().strip() if os.path.exists(p) else "unknown"
def label(name):
    """libcheck.py: "being made" before it writes the names, the SDK that it read when it is done"""
    with open(j("build", MADE), "w") as f: f.write(name)
def main(a):
    if a: print(__doc__); return 2
    bad = odd(folder()); print(f"SDK {NAME}: every file fits" if not bad else f"{len(bad)} files are not those of config/sdk.csv: {bad[:8]}"); return 1 if bad else 0
if __name__ == "__main__": sys.exit(main(sys.argv[1:]))
