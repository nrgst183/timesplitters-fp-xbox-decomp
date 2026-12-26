"""tools/linkaudit.py on two small programs made here: no file of the user, no value of the game. A mistake is planted into ours, and the audit has to name its kind; the clean program has to pass.
usage: python tools/test_linkaudit.py"""
import os, struct, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkaudit as L
W = lambda *x: struct.pack(f"<{len(x)}I", *x)
ORDER = ("start", "far", "size", "table", "fill", "times", "one", "two")
def code(at, a):
    """functions as bytes and the offsets of their absolute addresses; a: {name: address of the data}"""
    call = lambda here, f: b"\xe8" + struct.pack("<i", at[f] - here - 5); out = {}
    def f(name, *parts):
        b = b""; rel = []
        for p in parts:
            if isinstance(p, tuple):
                if p[0] == "call": b += call(at[name] + len(b), p[1]); continue
                if p[1]: rel.append(len(b))
                b += W(p[0])
            else: b += p
        out[name] = b, rel
    f("start", b"\x6a\x40", b"\x68", (a["rec"], 1), ("call", "fill"), b"\x83\xc4\x08\xa1", (a["far"], 1), b"\x03\x05", (a["rec8"], 1), b"\x03\x05", (a["value"], 1), b"\xc3")      # fill(rec, 64); far + rec[2] + value
    f("far", b"\xa1", (a["rec8"], 1), b"\x05", (a["number"], 0), b"\xc3")
    f("size", b"\x68", a["six"], ("call", "times"), b"\x59\xc3")                      # times(a number that looks like the address of a function)
    f("table", b"\xb8", (a["table"], 1), b"\xff\x10\xc3", b"\x90" * 8)
    f("fill", b"\x57\x8b\x7c\x24\x08\x8b\x4c\x24\x0c\xc1\xe9\x02\x33\xc0\xf3\xab\x5f\xc3")
    f("times", b"\x8b\x44\x24\x04\x6b\xc0\x06\xc3")
    f("one", b"\xb8\x01\0\0\0\xc3"); f("two", ("call", "size"), ("call", "table"), b"\xc3")
    return out
def program(folder, name, text, rdata, data, over=(), swap=None, ours=False):
    """an XBE, and for ours the PE with its relocations, the map and the list of objects"""
    at = {n: text + 0x40 * k for k, n in enumerate(ORDER)}; a = {"rec": data + 0x40, "rec8": data + 0x48, "far": data + 0x100, "value": data + 4, "number": 77, "table": rdata + 0x40, "six": (0x12040, 0)}; a.update(over); fs = code(at, a)
    T = bytearray(0x400); rel = []
    for n, (b, r) in fs.items(): o = at[n] - text; T[o:o + 0x40] = b.ljust(0x40, b"\x90"); rel += [at[n] + x for x in r]
    R = bytearray(0x100); entries = [at["one"], at["two"], at["one"]]
    if swap: swap(entries)
    R[0x40:0x4C] = W(*entries); rel += [rdata + 0x40 + 4 * k for k, e in enumerate(entries) if e]; D = bytearray(0x20); D[4:8] = W(a.get("start value", 5)); D[8:12] = W(9)
    secs = [(".text", text, 0x400, 0x1000, T, 0x16), (".rdata", rdata, 0x100, 0x1400, R, 6), (".data", data, 0x200, 0x1500, D, 7)]; x = bytearray(0x1600); base = 0x10000
    for o, v in ((0x104, base), (0x118, base + 0x400), (0x11C, 3), (0x120, base + 0x200), (0x128, at["two"] ^ L.ENTRY), (0x12C, rdata), (0x130, a.get("stack", 0x10000)), (0x158, rdata + 0x80 ^ L.KERNEL), (0x164, base + 0x700)): x[o:o + 4] = W(v)
    for k, (n, va, vs, raw, b, fl) in enumerate(secs): x[0x200 + 56 * k:0x218 + 56 * k] = W(fl, va, vs, raw, len(b), base + 0x300 + 16 * k); x[0x300 + 16 * k:0x300 + 16 * k + len(n)] = n.encode(); x[raw:raw + len(b)] = b
    open(os.path.join(folder, name), "wb").write(x)
    if not ours: return at
    e = bytearray(0x400); e[60:64] = W(64); e[64:68] = b"PE\0\0"; e[70:72] = struct.pack("<H", 4); e[84:86] = struct.pack("<H", 224); e[64 + 52:64 + 56] = W(0x400000); body = b"".join(W((v - 0x1000) & ~4095, 12) + struct.pack("<HH", 3 << 12 | (v - 0x1000) & 4095, 0) for v in sorted(rel))
    for k, (n, va, size, raw) in enumerate([(n, va - 0x1000, vs, 0) for n, va, vs, *_ in secs] + [(".reloc", 0x90000, len(body), len(e))]): o = 64 + 24 + 224 + 40 * k; e[o:o + 32] = struct.pack("<8s6I", n.encode(), size, va, size, raw, 0, 0)
    open(os.path.join(folder, "game.exe"), "wb").write(e + body)
    label = {**{at[n]: ("f", f"_sub_{RETAIL[n]:X}") for n in ORDER}, data: ("", "_dword_19000"), data + 0x40: ("", "_dword_19040"), data + 0x100: ("", "_dword_19100"), rdata + 0x40: ("", "_off_18040")}
    if a["rec8"] != data + 0x48: label[a["rec8"]] = "", "_dword_19048"
    open(os.path.join(folder, "game.map"), "w").write("".join(f" 0001:{0:08x}       {n}     {v - 0x1000 + 0x400000:08x} {k:3} a.obj\n" for v, (k, n) in sorted(label.items()))); open(os.path.join(folder, "link.rsp"), "w").write("")
RETAIL = {n: 0x12000 + 0x40 * k for k, n in enumerate(ORDER)}; OT, OR, OD = 0x15000, 0x1B000, 0x1C000; zero = lambda k: lambda e: e.__setitem__(k, 0)
CASES = [("clean", {}, None, None), ("a number that is another", {"number": 78}, None, "number differs"), ("a number turned into the address of a function", {"six": (OT + 0x40, 1)}, None, "address for a number"),
         ("an address kept as retail's number", {"far": 0x19100}, None, "number for an address"), ("an object cut short: its third word stands elsewhere", {"rec8": OD + 0x180}, None, "object cut up"),
         ("an offset 4 too far", {"value": OD + 8}, None, "another object or offset"), ("an entry of a table 0", {}, zero(1), "entry missing"), ("two entries exchanged", {}, lambda e: e.reverse() or e.__setitem__(0, e[1]), "another object or offset"),
         ("a start value lost", {"start value": 0}, None, "entry missing"), ("a smaller stack", {"stack": 0x8000}, None, "header")]
def main():
    bad = 0
    os.makedirs(L.j("build"), exist_ok=True)
    with tempfile.TemporaryDirectory(dir=L.j("build")) as d:
        program(d, "retail.xbe", 0x12000, 0x18000, 0x19000)
        for what, over, swap, want in CASES:
            program(d, "default.xbe", OT, OR, OD, over, swap, True)
            if want == "number for an address":                                      # its relocation goes too
                b = bytearray(open(os.path.join(d, "game.exe"), "rb").read()); k = b.index(struct.pack("<H", 3 << 12 | (OT + 16 - 0x1000) & 4095), 0x400); b[k:k + 2] = b"\0\0"; open(os.path.join(d, "game.exe"), "wb").write(b)
            s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), {v: 0x40 for v in RETAIL.values()}), L.Ours(d, {})); s.match = set(RETAIL.values()); s.run(); kinds = {f[0] for f in s.faults + s.known + s.other}; ok = kinds == set() if want is None else want in kinds
            bad += not ok; print("ok  " if ok else "BAD ", what, sorted(kinds), "" if ok else [f"{k} {t:#x} {v:#x} {x}" for k, t, v, x in s.faults + s.other])
    def refused(p):
        try: L.inside(p); return False
        except SystemExit: return True
    ok = not refused(L.j("build", "a", "list.csv")) and all(map(refused, (L.j("list.csv"), L.j("build"), L.j("build", "..", "list.csv"), L.j("buildx", "list.csv")))); bad += not ok; print("ok  " if ok else "BAD ", "--list outside build/ is refused")
    print(f"{len(CASES) + 1 - bad} of {len(CASES) + 1}"); return 1 if bad else 0
if __name__ == "__main__": sys.exit(main())
