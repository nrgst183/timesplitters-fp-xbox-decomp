"""First link: the objects of src/, the generated start values and the libraries of the user's XDK. Local use only: everything goes into build/link, or another folder inside build/ (git-ignored). Any other place is refused.

usage: python tools/link.py [--out DIR] [--fesl-offline] [--force] [--image]
  --fesl-offline     take standins/fesl for the network library FESL (no source, no library): always "no connection". No reconstruction, compared with nothing, counted nowhere
  --force            link in spite of names without an owner, only to see what the steps behind it say: such a program is not to be run
  --image            make default.xbe of it with the XDK's imagebld; the keys and marks of the certificate come from the user's own orig/default.xbe, so that profiles and saves of one are read by the other
  --help             print this and do nothing (an unknown option is refused as well)

One name for two spellings (functions the original's linker folded, library functions under a raw name) is bridged by weak externals in names.obj, by the address in
config/symbols*. link.csv lists what stops the link, sorted by kind."""
import collections, csv, os, re, struct, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gendata as G
C = G.C
RUNTIME = {"_sub_3C83D8": "??2@YAPAXI@Z", "_sub_3C837D": "??3@YAXPAX@Z"}           # new and delete: src/a/swizzle.cpp

def obj(path, code, symbols, relocs=()):
    """a small object: one section of code and [(name, value, section, class, default name of a weak external)]"""
    table = bytearray(); strs = bytearray(4); index = {}; todo = list(symbols)
    for n, v, sc, cls, weak in todo:
        index[n] = len(table) // 18; e = n.encode(); f = struct.pack("<II", 0, len(strs)) if len(e) > 8 else e.ljust(8, b"\0")
        if len(e) > 8: strs += e + b"\0"
        table += struct.pack("<8sIhHBB", f, v, sc, 0x20 if sc > 0 else 0, cls, 1 if weak else 0)
        if weak: table += struct.pack("<II10x", index[weak], 3)                      # 3: search for the default as an alias
    struct.pack_into("<I", strs, 0, len(strs)); rel = b"".join(struct.pack("<IIH", o, index[n], t) for o, n, t in relocs)
    head = struct.pack("<8s6IHHI", b".text", 0, 0, len(code), 60 if code else 0, 60 + len(code) if rel else 0, 0, len(relocs), 0, 0x60500020)
    open(path, "wb").write(struct.pack("<HHIIIHH", 0x14C, 1, 0, 60 + len(code) + len(rel), len(table) // 18, 0, 0) + head + code + rel + table + strs)

def like(img, out):
    """title, media, region, stack and the inserted files as in the header of the user's own file; the parts are written beside the program"""
    u = lambda o: struct.unpack_from("<I", img.d, o)[0]; c = u(0x118) - u(0x104); f = [f"/stack:{u(0x130):#x}", "/testname:local build"]
    f += [f"/{k}:{u(c + o):#x}" for k, o in (("testid", 8), ("testmediatypes", 0x9C), ("testregion", 0xA0), ("testratings", 0xA4), ("testversion", 0xAC))] + (["/limitmem"] if u(0x124) & 4 else [])
    for name, va, size, _, _ in img.sections:
        if name in ("$$XTINFO", "$$XTIMAGE", "$$XSIMAGE") or name.startswith(("dsstdfx", "xbreadfail")):
            p = os.path.join(out, name.strip("$") + ".bin"); open(p, "wb").write(img.read(va, size)); f.append({"$$XTINFO": f"/titleinfo:{p}", "$$XTIMAGE": f"/titleimage:{p}", "$$XSIMAGE": f"/defaultsaveimage:{p}"}.get(name, f"/insertfile:{p},{name}"))
    return f

OF_THE_FILE = ((0xB0, 16), (0xC0, 16), (0xD0, 256), (0x1D4, 4), (0x1D8, 4), (0x1DC, 16))   # LAN key, signature key, the other titles' keys, online service, flags, the rest. Time and name stay ours
def certificate(img, path):
    """put these places of the certificate of orig/default.xbe into a built image; the values are never printed or written anywhere else"""
    b = bytearray(open(path, "rb").read()); at = lambda d: struct.unpack_from("<I", d, 0x118)[0] - struct.unpack_from("<I", d, 0x104)[0]; x, y = at(img.d), at(b)
    if struct.unpack_from("<I", img.d, x)[0] != 0x1EC or struct.unpack_from("<I", b, y)[0] != 0x1EC: sys.exit("INCOMPLETE: a certificate of another size: nothing was taken over")
    for o, n in OF_THE_FILE: b[y + o:y + o + n] = img.d[x + o:x + o + n]
    open(path, "wb").write(b)

def main():
    a = sys.argv; k = a.index("--out") + 1 if "--out" in a else 0; odd = [x for i, x in enumerate(a[1:], 1) if i != k and x not in ("--out", "--fesl-offline", "--force", "--image")]
    if "--help" in a or "-h" in a: print(__doc__); return 0
    if odd or k == len(a): print("not known, or without its value:", *odd or ["--out"], "\n" + __doc__); return 2
    out = G.inside(os.path.abspath(a[a.index("--out") + 1] if "--out" in a else C.j("build", "link"))); os.makedirs(out, exist_ok=True)
    img = G.Image(); g = G.Game(img); d = G.Data(img, g); data = os.path.join(out, "gamedata.obj"); d.write(data)
    if G.verify(data, d) or G.unlinked(d): sys.exit("INCOMPLETE: the generated start values do not equal the original: python tools/gendata.py")
    given = {t[0] for t in g.defs.values() if not t[2]} | set(d.symbols()) | g.libnames
    asked = {n for n in list(g.want) + [t[0] for t in d.rel.values()] if n not in given and n not in g.libnames}; at = lambda n: C.lookup(g.addr, n.lstrip("_"))
    here = {x: t[0] for x, t in g.defs.items() if not t[2]}
    for x, n in g.lib.items(): here.setdefault(x, n)
    for n in g.libnames:
        if at(n) is not None and n in g.addr or n.lstrip("_") in g.addr: here.setdefault(g.addr.get(n, g.addr.get(n.lstrip("_"))), n)
    pair = {n: RUNTIME.get(n) or here.get(at(n)) for n in asked}; pair = {n: t for n, t in pair.items() if t and t != n}; left = sorted(asked - set(pair))
    fesl = [n for n in left if (img.section(at(n) or 0) or [""])[0] == ".text" and 0x3A9CB0 <= at(n) < 0x3C837C]
    extra = []
    if "--fesl-offline" in a:
        r = C.compile_all([C.j("standins", "fesl", "fesl_offline.cpp")])[0]
        if r[1]: sys.exit("INCOMPLETE: standins/fesl/fesl_offline.cpp does not compile:\n" + r[2])
        extra.append(r[3]); there = {x[0] for x in G.coff(r[3])[1].values() if x[4] == 2 and x[2] > 0}; left = [n for n in left if n not in there]; pair = {n: m for n, m in pair.items() if n not in there}
        pair.update({n: m for n in left for m in there if m.startswith(n + "@")}); left = [n for n in left if n not in pair]      # the convention is in the name
    names = os.path.join(out, "names.obj"); obj(names, b"", [(t, 0, 0, 2, None) for t in sorted(set(pair.values()))] + [(n, 0, 0, 105, t) for n, t in sorted(pair.items())]); extra.append(names)
    print(f"bridged by address: {len(pair)}; without an owner: FESL {len([n for n in left if n in fesl])}, others {[n for n in left if n not in fesl]}")
    xdk, env = C.toolchain(); exe = os.path.join(out, "game.exe"); rsp = os.path.join(out, "link.rsp")
    with open(rsp, "w") as f: f.write("\n".join(["/nologo", "/subsystem:xbox", "/fixed:no", "/incremental:no", "/opt:ref", "/opt:icf", "/nodefaultlib:libcmt", "/stack:0x10000", "/heap:0x100000,0x1000", f'/libpath:"{os.path.join(xdk, "lib")}"', f'/out:"{exe}"', f'/map:"{os.path.join(out, "game.map")}"']
        + (["/force:unresolved"] if "--force" in a else []) + [f'"{o}"' for o in g.objects + [data] + extra] + [l + ".lib" for l in G.LIBS]))
    C.slots.take("check"); r = subprocess.run([os.path.join(xdk, "bin", "vc71", "Link.Exe"), "@" + rsp], capture_output=True, text=True, errors="replace", env=env, cwd=out); text = r.stdout + r.stderr; open(os.path.join(out, "link.log"), "w").write(text)
    kinds = collections.Counter(re.findall(r"(?:error|warning) (LNK\d+)", text)); print("Link.Exe ended with", r.returncode, dict(kinds)); seen = {}
    for m in re.finditer(r"(\S+) : (error|warning) (LNK\d+): (.*)", text): seen.setdefault((m[3], m[4]), os.path.basename(m[1]))
    with open(os.path.join(out, "link.csv"), "w", newline="") as f: w = csv.writer(f); w.writerow(["code", "message", "first seen in"]); w.writerows((*k, v) for k, v in sorted(seen.items()))
    if r.returncode or "--image" not in a: return r.returncode
    r = subprocess.run([os.path.join(xdk, "bin", "imagebld.exe"), "/nologo", f"/in:{exe}", f"/out:{os.path.join(out, 'default.xbe')}", "/nolibwarn", *like(img, out)], capture_output=True, text=True, errors="replace", env=env, cwd=out)
    print("imagebld ended with", r.returncode, (r.stdout + r.stderr)[-1500:])
    if not r.returncode: certificate(img, os.path.join(out, "default.xbe"))
    return r.returncode
if __name__ == "__main__": sys.exit(main())
