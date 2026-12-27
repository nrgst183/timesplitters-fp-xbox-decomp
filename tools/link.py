"""First link: the objects of src/, the generated start values and the libraries of the user's XDK. Local use only: everything goes into build/link (git-ignored).

usage: python tools/link.py [--out DIR] [--fesl-offline | --fesl-mixed | --fesl-stops BORDER,.. | --fesl-trial] [--force] [--image]
  --fesl-offline     take standins/fesl for the network library FESL (no source, no library): always "no connection". No reconstruction, compared with nothing, counted nowhere
  --fesl-mixed       the stand-in, and in its place what src/fesl answers completely: whole borders of config/fesl_borders.csv (tools/fesl.py tells the rule). Offline as before. DIR/fesl.csv says who answers what
  --fesl-stops B,..  as --fesl-mixed, and these borders go over although functions are missing: each of those is a stop with its address in eax and its name in the map. For trying out, no offline build
  --fesl-trial       A TRIAL, never the offline build and counted nowhere: src/fesl whole, also what does not match, and nothing of the stand-in; what nobody has written is a stop as above
                     (a method declared without a body and without an address: with 0 for the address).
                     Goes only into a folder with "trial" in its name (without --out: build/link_trial) and leaves TRIAL.txt there
  --force            link in spite of names without an owner, only to see what the steps behind it say: such a program is not to be run
  --image            make default.xbe of it with the XDK's imagebld; the keys and marks of the certificate come from the user's own orig/default.xbe, so that profiles and saves of one are read by the other
  --help             print this and do nothing (an unknown option is refused as well)

One name for two spellings (functions the original's linker folded, library functions under a raw name) is bridged by weak externals in names.obj, by the address in
config/symbols*. link.csv lists what stops the link, sorted by kind."""
import collections, csv, os, re, struct, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gendata as G, fesl as F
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

def like(img, out, trial=False):
    """title, media, region, stack and the inserted files as in the header of the user's own file; the parts are written beside the program"""
    u = lambda o: struct.unpack_from("<I", img.d, o)[0]; c = u(0x118) - u(0x104); f = [f"/stack:{u(0x130):#x}", "/testname:FESL trial" if trial else "/testname:local build"]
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

def fesl(out, forced, trial=False):
    """compile src/fesl and the stand-in, decide who answers what, and write the objects to be linked: (paths taken, {object of the store: object to link}, borders gone over, {address: file})"""
    t, b = F.table(), F.borders(); src = [p for p in C.sources() if C.relative(p).startswith("src/fesl/")]; rows, problems = C.check_all(src) if src else ([], [])
    if [x for x in forced if x not in b]: sys.exit(f"NOT PROCESSED: no such border: {[x for x in forced if x not in b]}; there are {list(b)}")
    if any(k == "ERROR" for k, _, _ in problems): sys.exit(f"INCOMPLETE: {next(x for x in problems if x[0] == 'ERROR')}")
    done = F.states(rows, t, b); where = {r["address"]: r["file"] for r in rows if done.get(r["address"]) in ("matching", "written")}; sure = {x for x, k in done.items() if k == "matching"}; made = {C.relative(p): o for p, _, _, o in C.compile_all(src + [F.STAND_IN])}; stand = C.relative(F.STAND_IN); read = lambda f: open(made[f], "rb").read()
    if trial:                                                                        # every file as it is, no border asked, no stand-in
        print("TRIAL: src/fesl whole in place of the stand-in, with", sum(k == "written" for k in done.values()), "functions that do not match; no offline build, counted nowhere"); at = {C.relative(p): p for p in src}; return [at[f] for f in F.in_turn(at, C.load_syms())], {}, list(b), where, None
    gone, use, rest, odd = F.mix({f: read(f) for f in made if f != stand}, read(stand), C.load_syms(), t, b, where, sure, forced)
    if odd: sys.exit(f"INCOMPLETE: src/fesl and the stand-in both define {odd}, and no border of config/fesl_borders.csv owns them")
    d = os.path.join(out, "fesl"); os.makedirs(d, exist_ok=True); swap = {}
    for f, x in [*use.items(), (stand, rest)]:
        p = os.path.join(d, os.path.basename(f) + ".obj"); swap[made[f]] = p
        with open(p, "wb") as h: h.write(x)
    return [C.j(*f.split("/")) for f in F.in_turn(use, C.load_syms())], swap, gone, where, made[stand]
def told(out, gone, where, stops, trial=False):
    """DIR/fesl.csv: who answers each function of FESL in this program"""
    t, b = F.table(), F.borders(); live = set().union(*(F.reach(k, t, b) for k in gone)) if gone else set(); held = {a for k, x in b.items() if k not in gone for a in x[0]}
    if trial: live = set(t)
    with open(os.path.join(out, "fesl.csv"), "w", newline="") as f:
        w = csv.writer(f); w.writerow(["address", "answered by", "file", "system link"])
        for a, r in sorted(t.items()): w.writerow([hex(a), "src/fesl" if a in live and a in where else "a stop" if a in stops else "the stand-in" if a in held else "not in this program", where.get(a, ""), r["system_link"]])
    if trial: print(f"TRIAL: {len(set(where))} functions of src/fesl, stops {len(stops)}, no stand-in"); return
    print(f"FESL: from src/fesl {gone or 'nothing'} ({len(live & set(where))} functions), stops {len(stops)}, the stand-in answers the other {len([k for k, x in b.items() if k not in gone and x[0]])} borders")

def main():
    a = sys.argv; values = [a.index(x) + 1 for x in ("--out", "--fesl-stops") if x in a]; k = max(values, default=0); odd = [x for i, x in enumerate(a[1:], 1) if i not in values and x not in ("--out", "--fesl-offline", "--fesl-mixed", "--fesl-stops", "--fesl-trial", "--force", "--image")]
    trial = "--fesl-trial" in a; mixed = trial or "--fesl-mixed" in a or "--fesl-stops" in a; odd += ["--fesl-trial together with a mixture"] if trial and ("--fesl-mixed" in a or "--fesl-stops" in a) else []; odd += ["--fesl-offline together with a mixture"] if mixed and "--fesl-offline" in a else []
    if "--help" in a or "-h" in a: print(__doc__); return 0
    if odd or k == len(a): print("not known, or without its value:", *odd or ["--out or --fesl-stops"], "\n" + __doc__); return 2
    out = os.path.abspath(a[a.index("--out") + 1] if "--out" in a else C.j("build", "link_trial" if trial else "link"))
    if not C.below_build(out): print("NOT PROCESSED: --out has to lie below build/: what is written there holds values of the original"); return 2      #
    if trial != ("trial" in os.path.basename(out).lower()): print('NOT PROCESSED: a trial goes into a folder with "trial" in its name, and nothing else does'); return 2
    os.makedirs(out, exist_ok=True)
    if trial:
        with open(os.path.join(out, "TRIAL.txt"), "w") as f: f.write("A trial: src/fesl whole, also functions that do not match, and stops for what is not written. Not the offline build, counted nowhere.\n")
    forced = a[a.index("--fesl-stops") + 1].split(",") if "--fesl-stops" in a else []; taken, swap, gone, where, stand = fesl(out, forced, trial) if mixed else ([], {}, [], {}, None)
    img = G.Image(); g = G.Game(img, taken); d = G.Data(img, g); data = os.path.join(out, "gamedata.obj"); d.write(data)
    if G.verify(data, d) or G.unlinked(d): sys.exit("INCOMPLETE: the generated start values do not equal the original: python tools/gendata.py")
    extra = []
    given = {t[0] for t in g.defs.values() if not t[2]} | set(d.symbols()) | g.libnames
    asked = {n for n in list(g.want) + [t[0] for t in d.rel.values()] if n not in given and n not in g.libnames}; at = lambda n: C.lookup(g.addr, n.lstrip("_"))
    here = {x: t[0] for x, t in g.defs.items() if not t[2]}
    if mixed:                                                                         # who defines and who asks is read from the objects as they are linked: src/fesl and the stand-in have given up names
        g.objects = [swap.get(o, o) for o in g.objects]; extra += [swap[stand]] if stand else []; every = [open(o, "rb").read() for o in g.objects + extra]; names = set().union(*map(F.defined, every)); at = lambda n: F.place(g.addr, n)
        given = names | set(d.symbols()) | g.libnames; asked = set().union(*map(F.asked, every)) | {t[0] for t in d.rel.values()}; asked -= given; here = {at(n): n for n in sorted(names) if at(n) is not None}
    for x, n in g.lib.items(): here.setdefault(x, n)
    for n in g.libnames:
        if at(n) is not None and n in g.addr or n.lstrip("_") in g.addr: here.setdefault(g.addr.get(n, g.addr.get(n.lstrip("_"))), n)
    pair = {n: RUNTIME.get(n) or here.get(at(n)) for n in asked}; pair = {n: t for n, t in pair.items() if t and t != n}; left = sorted(asked - set(pair))
    fesl_ = [n for n in left if (img.section(at(n) or 0) or [""])[0] == ".text" and 0x3A9CB0 <= at(n) < 0x3C837C]
    if "--fesl-offline" in a:
        r = C.compile_all([C.j("standins", "fesl", "fesl_offline.cpp")])[0]
        if r[1]: sys.exit("INCOMPLETE: standins/fesl/fesl_offline.cpp does not compile:\n" + r[2])
        extra.append(r[3]); there = {x[0] for x in G.coff(r[3])[1].values() if x[4] == 2 and x[2] > 0}; left = [n for n in left if n not in there]; pair = {n: m for n, m in pair.items() if n not in there}
        pair.update({n: m for n in left for m in there if m.startswith(n + "@")}); left = [n for n in left if n not in pair]      # the convention is in the name
    if mixed:
        stops = {n: at(n) for n in fesl_}; stops.update({n: 0 for n in left if trial and at(n) is None and n[0] == "?" and not re.search(r"@@[0-9]", n)}); p = os.path.join(out, "stops.obj"); order = sorted(set(stops.values())); obj(p, b"".join(map(F.stop, order)), [(n, 16 * order.index(x), 1, 2, None) for n, x in sorted(stops.items())])
        extra += [p] if stops else []; left = [n for n in left if n not in stops]; told(out, gone, where, set(order), trial); [print("stop:", hex(x), n) for n, x in sorted(stops.items(), key=lambda q: q[1])]
    names = os.path.join(out, "names.obj"); obj(names, b"", [(t, 0, 0, 2, None) for t in sorted(set(pair.values()))] + [(n, 0, 0, 105, t) for n, t in sorted(pair.items())]); extra.append(names)
    print(f"bridged by address: {len(pair)}; without an owner: FESL {len([n for n in left if n in fesl_])}, others {[n for n in left if n not in fesl_]}")
    xdk, env = C.toolchain(); import sdk; bad = sdk.odd(xdk)
    if bad: sys.exit(f"INCOMPLETE: files of the SDK are not those of config/sdk.csv: {bad[:8]}")
    exe = os.path.join(out, "game.exe"); rsp = os.path.join(out, "link.rsp")
    with open(rsp, "w") as f: f.write("\n".join(["/nologo", "/subsystem:xbox", "/fixed:no", "/incremental:no", "/opt:ref", "/opt:icf", "/nodefaultlib:libcmt", "/stack:0x10000", "/heap:0x100000,0x1000", f'/libpath:"{os.path.join(xdk, "lib")}"', f'/out:"{exe}"', f'/map:"{os.path.join(out, "game.map")}"']
        + (["/force:unresolved"] if "--force" in a else []) + [f'"{o}"' for o in g.objects + [data] + extra] + [l + ".lib" for l in G.LIBS]))
    C.slots.take("check"); r = subprocess.run([os.path.join(xdk, "bin", "vc71", "Link.Exe"), "@" + rsp], capture_output=True, text=True, errors="replace", env=env, cwd=out); text = r.stdout + r.stderr; open(os.path.join(out, "link.log"), "w").write(text)
    kinds = collections.Counter(re.findall(r"(?:error|warning) (LNK\d+)", text)); print("Link.Exe ended with", r.returncode, dict(kinds)); seen = {}
    for m in re.finditer(r"(\S+) : (error|warning) (LNK\d+): (.*)", text): seen.setdefault((m[3], m[4]), os.path.basename(m[1]))
    with open(os.path.join(out, "link.csv"), "w", newline="") as f: w = csv.writer(f); w.writerow(["code", "message", "first seen in"]); w.writerows((*k, v) for k, v in sorted(seen.items()))
    if r.returncode or "--image" not in a: return r.returncode
    r = subprocess.run([os.path.join(xdk, "bin", "imagebld.exe"), "/nologo", f"/in:{exe}", f"/out:{os.path.join(out, 'default.xbe')}", "/nolibwarn", *like(img, out, trial)], capture_output=True, text=True, errors="replace", env=env, cwd=out)
    print("imagebld ended with", r.returncode, (r.stdout + r.stderr)[-1500:])
    if not r.returncode: certificate(img, os.path.join(out, "default.xbe"))
    return r.returncode
if __name__ == "__main__": sys.exit(main())
