"""tools/linkaudit.py on two small programs made here: no file of the user, no value of the game. A mistake is planted into ours, and the audit has to name its kind; the clean program has to pass.
usage: python tools/test_linkaudit.py"""
import os, struct, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkaudit as L
W = lambda *x: struct.pack(f"<{len(x)}I", *x)
ORDER = ("start", "far", "size", "table", "fill", "times", "one", "two", "cases", "walk", "pair", "seven", "eight", "least", "ask", "holder", "boot", "boot2", "bye", "bye2", "reader")
NAMELESS = ("boot", "boot2", "bye", "bye2")      # start functions and the exit functions they register: no name on record, as FESL's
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
    f("start", b"\x6a" + bytes([a["length"]]), b"\x68", (a["rec"], 1), ("call", "fill"), b"\x83\xc4\x08\xa1", (a["far"], 1), b"\x03\x05", (a["rec8"], 1), b"\x03\x05", (a["value"], 1), b"\xc3")      # fill(rec, 64); far + rec[2] + value
    f("far", b"\xa1", (a["rec8"], 1), b"\x05", (a["number"], 0), b"\xc3")
    f("size", b"\x68", a["six"], ("call", "times"), b"\x59\xc3")                      # times(a number that looks like the address of a function)
    f("table", b"\xb8", (a["table"], 1), b"\xff\x10\xc3", b"\x90" * 8)
    f("fill", b"\x57\x8b\x7c\x24\x08\x8b\x4c\x24\x0c\xc1\xe9\x02\x33\xc0\xf3\xab\x5f\xc3")
    f("times", b"\x8b\x44\x24\x04\x6b\xc0\x06\xc3")
    sister = {"number": ((b"\xb8\x07\0\0\0",), (b"\xb8\x08\0\0\0",)), "call": ((("call", "times"),), (("call", "size"),)), "place": ((b"\xa1", (a["rec8"], 1)), (b"\xa1", (a["far"], 1))), "static": ((b"\xa1", (a["quiet"], 1)), (b"\xa1", (a["quiet 2"], 1))), "nothing": ((b"\xb8\x07\0\0\0",),) * 2}[a["sisters"]]
    f("seven", *sister[0], b"\x40\xc3"); f("eight", *sister[1], b"\x40\xc3")      # one function twice but for one thing; only a table leads to them
    for n, k in (("boot", ""), ("boot2", " 2")): f(n, b"\x68", (a["code" + k], 0), b"\x68", (a["text" + k], 1), b"\xb9", (a["tag" + k], 1), b"\x68", (at[a["bye" + k]], 1), ("call", "one"), b"\x83\xc4\x0c\xc3")
    f("bye", b"\xa1", (a["tag"] + 12, 1), b"\xc3"); f("bye2", b"\xa1", (a["tag 2"] + 4, 1), b"\x40\xc3")
    f("reader", *((b"\xa1", (a["tag"], 1), b"\xa1", (a["tag 2"], 1)) if a["read"] == "tags" else (b"\xa1", (a["quiet"], 1), b"\xa1", (a["quiet 2"], 1)) if a["read"] == "quiet" else tuple(x for q in a["row objects"] for x in (b"\xa1", (a["rows at"] + q, 1))) if a["read"] == "rows" else ()), b"\xc3")
    f("holder", b"\xc7\x01", (a["once"], 1), b"\xc7\x02", (a["again"], 1), b"\xa1", (a["fixed"], 1), b"\x8b\x15", (a["fixed 2"], 1), b"\xc3")      # stores the tables of two classes, reads one constant twice
    f("least", b"\x57\x8b\x7c\x24\x08", b"\x83\x7c\x24\x0c\x24\x72\x09" if a["check"] else b"\x90" * 7, b"\xb9\x09\0\0\0\x33\xc0\xf3\xab\x5f\xc3")      # least(to, size): clears 36 bytes, with the check only when size is 36 or more
    f("ask", b"\x8b\x44\x24\x04", b"\x6a" + bytes([a["asked"]]) if a["asked"] else b"\x50\x90", b"\x68", (a["box"], 1), ("call", "least"), b"\x83\xc4\x08\xa1", (a["next"], 1), b"\xc3")      # least(box, a constant or what it was given)
    f("walk", b"\xb8", (a["list"], 1), b"\xbf", (a["list end"], 1), b"\x3b\xc7\xc3"); f("pair", b"\xc7\x01", (a["list end"], 1), b"\xc7\x41\x04", (a["second"], 1), b"\xc3")      # runs a list from its begin to its end; stores two tables in an object, as a constructor does
    f("one", b"\xb8\x01\0\0\0\xc3"); f("two", ("call", "size"), ("call", "table"), b"\xc3")
    x = at["cases"]; f("cases", b"\x8b\x44\x24\x04\xff\x24\x85", (x + 16, 1), b"\xc3" + b"\x90" * 4, *((x + c, 1) for c in a["cases"]))      # switch: behind the code, on a multiple of 16, its table of jumps
    return out
def program(folder, name, text, rdata, data, over=(), swap=None, ours=False):
    """an XBE, and for ours the PE with its relocations, the map and the list of objects"""
    at = {n: text + 0x40 * k for k, n in enumerate(ORDER)}; a = {"rec": data + 0x40, "rec8": data + 0x48, "far": data + 0x100, "value": data + 4, "number": 77, "table": rdata + 0x40, "list": rdata + 0xA0, "list end": rdata + 0xB0, "second": rdata + 0xBC, "sisters": "number", "check": True, "asked": 16, "box": data + 0x140, "next": data + 0x150, "once": rdata + 0xD0, "again": rdata + 0xD0, "fixed": data + 0x1000, "fixed 2": data + 0x1000, "code": 7, "code 2": 8, "text": rdata + 0x10, "text 2": rdata + 0x18, "tag": data + 0x160, "tag 2": data + 0x170, "bye": "bye", "bye 2": "bye2", "quiet": data + 0x180, "quiet 2": data + 0x190, "read": "", "row objects": (0,), "rows at": rdata + 0x50, "six": (0x12040, 0), "length": 0x40, "cases": (11, 0, 11, 4)}; a.update(over); fs = code(at, a)
    T = bytearray(0x800); rel = []
    for n, (b, r) in fs.items(): o = at[n] - text; T[o:o + 0x40] = b.ljust(0x40, b"\x90"); rel += [at[n] + x for x in r]
    R = bytearray(0x100); R[0x10:0x20] = a.get("texts", b"AUTH\0\0\0\0PING\0\0\0\0"); entries = [at["one"], at["two"], at["one"]]
    run = [0, at["one"], at["two"], at["size"]]; tables = [at["one"], at["two"], at["size"], at["far"], at["one"], at["seven"], at["eight"]]      # the list, and behind it the two tables
    if "run" in a: run = [at[n] if n else 0 for n in a["run"]]
    if "tables" in a: tables = [at[n] for n in a["tables"]]
    if swap: swap(entries)
    hand = a["read"] == "through"                                                      # a start function names a pointer, only that one leads to the object behind it
    if hand: a["text"] = data + 0x10; fs = code(at, a)
    T = bytearray(0x800); rel = []
    for n, (b, r) in fs.items(): o = at[n] - text; T[o:o + 0x40] = b.ljust(0x40, b"\x90"); rel += [at[n] + x for x in r]
    R[0x40:0x4C] = W(*entries); rel += [rdata + 0x40 + 4 * k for k, e in enumerate(entries) if e]; R[0xD0:0xD4] = W(at["one"]); rel += [rdata + 0xD0]
    if a["again"] != rdata + 0xD0: R[0xD8:0xE0] = W(*(at[n] if n else 0 for n in a["copy"])); rel += [rdata + 0xD8 + 4 * k for k, n in enumerate(a["copy"]) if n]
    R[0xA0:0xCC] = W(*run, *tables); rel += [rdata + 0xA0 + 4 * k for k, e in enumerate(run + tables) if e]; D = bytearray(0x20); D[4:8] = W(a.get("start value", 5)); D[8:12] = W(a.get("last value", 9))
    for o, kind, v in a.get("rows", ()):                                               # a table of rows of 6 bytes at rdata + 0x50: "h" 2 bytes, "w" 4 bytes, "p" an address in rdata with its relocation, "n" the same number without one
        R[0x50 + o:0x50 + o + (2 if kind == "h" else 4)] = struct.pack("<H", v) if kind == "h" else W(v + rdata if kind in "pn" else v); rel += [rdata + 0x50 + o] if kind == "p" else []
    for n in a.get("drop", ()): o = at[n] - text; T[o:o + 0x40] = b"\x90" * 0x40; rel = [x for x in rel if not at[n] <= x < at[n] + 0x40]      # not in ours at all
    D[12:16] = W(a.get("cookie value", 0))
    if a["read"] == "listed": D[0x14:0x18] = W(a["tag 2"]); rel += [data + 0x14]           # only a word of data leads to the tag
    if hand: D[0x10:0x14] = W(data + 0x1A0); rel += [data + 0x10]
    secs = [(".text", text, 0x800, 0x1800, T, 0x16), (".rdata", rdata, 0x100, 0x1400, R, 6), (".data", data, 0x200, 0x1500, D, 7), ("XCODE", data + 0x1000, 0x20, 0x1600, a.get("constants", b"\xc3\x11\x22\x33").ljust(0x20, b"\0"), 0x16)]; x = bytearray(0x2000); base = 0x10000
    for o, v in ((0x104, base), (0x118, base + 0x400), (0x11C, len(secs)), (0x120, base + 0x200), (0x128, at["two"] ^ L.ENTRY), (0x12C, rdata), (0x130, a.get("stack", 0x10000)), (0x158, rdata + 0x80 ^ L.KERNEL), (0x164, base + 0x700)): x[o:o + 4] = W(v)
    for k, (n, va, vs, raw, b, fl) in enumerate(secs): x[0x200 + 56 * k:0x218 + 56 * k] = W(fl, va, vs, raw, len(b), base + 0x300 + 16 * k); x[0x300 + 16 * k:0x300 + 16 * k + len(n)] = n.encode(); x[raw:raw + len(b)] = b
    open(os.path.join(folder, name), "wb").write(x)
    if not ours: return at
    e = bytearray(0x400); e[60:64] = W(64); e[64:68] = b"PE\0\0"; e[70:72] = struct.pack("<H", len(secs) + 1); e[84:86] = struct.pack("<H", 224); e[64 + 52:64 + 56] = W(0x400000); body = b"".join(W((v - 0x1000) & ~4095, 12) + struct.pack("<HH", 3 << 12 | (v - 0x1000) & 4095, 0) for v in sorted(rel))
    for k, (n, va, size, raw) in enumerate([(n, va - 0x1000, vs, 0) for n, va, vs, *_ in secs] + [(".reloc", 0x90000, len(body), len(e))]): o = 64 + 24 + 224 + 40 * k; e[o:o + 32] = struct.pack("<8s6I", n.encode(), size, va, size, raw, 0, 0)
    open(os.path.join(folder, "game.exe"), "wb").write(e + body)
    label = {**{at[n]: ("f", f"_sub_{RETAIL[n]:X}") for n in ORDER if n not in NAMELESS}, data: ("", "_dword_19000"), data + 0x40: ("", "_dword_19040"), data + 0x100: ("", a.get("far name", "_dword_19100")), rdata + 0x40: ("", "_off_18040")}
    label[rdata + 0xD0] = "", "_off_180D0"; label[rdata + 0xE0] = "", "_behind"
    if a["again"] != rdata + 0xD0: label[rdata + 0xD8] = "", a.get("copy name", "_off_180D0$S2")
    label[data + 0x140] = "", "_dword_19140"; label[a["next"]] = "", "_dword_19150"
    for p, n in a.get("extra", {}).items(): label[p] = "", n
    if a.get("tag name"): label[a["tag 2"]] = "", "_dword_19170"
    if a["rec8"] != data + 0x48: label[a["rec8"]] = "", "_dword_19048"
    open(os.path.join(folder, "game.map"), "w").write("".join(f" 0001:{0:08x}       {n}     {v - 0x1000 + 0x400000:08x} {k:3} {a.get('files', {}).get(n, 'a.obj')}\n" for v, (k, n) in sorted(label.items()))); open(os.path.join(folder, "link.rsp"), "w").write("")
RETAIL = {n: 0x12000 + 0x40 * k for k, n in enumerate(ORDER)}; OT, OR, OD = 0x15000, 0x1B000, 0x1C000; SIZES = {v: 12 if n == "cases" else 0x40 for n, v in RETAIL.items()}; zero = lambda k: lambda e: e.__setitem__(k, 0)
CASES = [("clean", {}, None, None), ("a number that is another", {"number": 78}, None, "number differs"), ("a number turned into the address of a function", {"six": (OT + 0x40, 1)}, None, "address for a number"),
         ("an address kept as retail's number", {"far": 0x19100}, None, "number for an address"), ("an object cut short: its third word stands elsewhere", {"rec8": OD + 0x180}, None, "object cut up"),
         ("an offset 4 too far", {"value": OD + 8}, None, "another object or offset"), ("an entry of a table 0", {}, zero(1), "entry missing"), ("two entries exchanged", {}, lambda e: e.reverse() or e.__setitem__(0, e[1]), "another object or offset"),
         ("a start value lost", {"start value": 0}, None, "entry missing"), ("a string of the compiler where retail has an object", {"far name": "??_C@_01A@x?$AA@"}, None, "a string for an object"), ("a smaller stack", {"stack": 0x8000}, None, "header")]
def unaligned(d, bad, extra):
    """addresses in data that begin at no aligned word (0x54C312): right ones are not named, wrong ones always are, in our data as a fault and in a library as a place that counts; and the compared value never hides what stands beside it. Each through the whole audit"""
    T = (("h", 5), ("p", 0x40), ("h", 1), ("p", 0x44), ("h", 0), ("p", 0x48), ("h", 7), ("h", 3))      # rows: count, address; behind them two plain numbers
    def lay(t):
        o = 0; out = []
        for k, v in t: out.append((o, k, v)); o += 2 if k == "h" else 4
        return out
    def run(ours, retail=T, library=False, objects=(0,), names={}, cut=None):
        base = {"read": "rows", "row objects": objects}; program(d, "retail.xbe", 0x12000, 0x18000, 0x19000, {**base, "rows": lay(retail)}); label = {OR + 0x50 + q: f"_off_{0x18050 + q:X}" for q in objects}
        program(d, "default.xbe", OT, OR, OD, {**base, "rows": lay(ours), "extra": {**label, **names}, "files": {n: "xlib:a.obj" for n in label.values()} if library else {}}, None, True)
        s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, {})); s.match = set(RETAIL.values())
        if cut:                                                                      # our section ends inside the table, as the comparison of data sees it
            read, u32, words = s.o.img.read, s.o.img.u32, s.words; short = lambda x: OR + 0x50 <= x < OR + 0x80
            def words_(): s.o.img.read = lambda x, n: read(x, min(n, max(0, cut - x)) if short(x) else n); s.o.img.u32 = lambda x: None if short(x) and x + 4 > cut else u32(x); words(); s.o.img.read, s.o.img.u32 = read, u32
            s.words = words_
        return s.run()
    put = lambda k, *v: T[:k] + v + T[k + len(v):]; at = lambda s: {(k, t) for k, t, *_ in s.faults}; other = lambda s: {(k, t) for k, t, *_ in s.other}; here = lambda x: any(0x18050 <= t < 0x18080 for _, t in x); alone = lambda s: {(k, t) for t, k, _ in s.undecided() if 0x18050 <= t < 0x18080}
    same, lib = run(T), run(T, library=True); K = "another object or offset"; res = [("rows of 6 bytes, all right: nothing named, in our data and in a library", not here(at(same)) and not here(other(lib)) and not here(at(lib)) and sum(x[4] for x in same.oddly) == 2 and not alone(same)),
        ("right addresses have a line of their own in the counts", same.count[".rdata", "verified: part of an address that begins at no aligned word, the same place"] >= 3)]
    far_ = put(1, ("p", 0x6C)); a = run(far_, far_, names={OR + 0x68: "_lonely"}); res += [("an address BEHIND the end of the last object that both have, at the same distance: not shown right", [x[4] for x in a.oddly if x[0] == 0x18052] == [False] and not any(t <= 0x1806C < t + n for t, _, n in a.piece))]
    for what, k, v in (("4 bytes too far", 1, ("p", 0x44)), ("2 bytes too far", 1, ("p", 0x42)), ("to another object", 1, ("p", 0xD0)), ("the LAST address of the table, missed by the first version", 5, ("p", 0x44))):
        a, b = run(put(k, v)), run(put(k, v), library=True); q = {1: 0x18052, 5: 0x1805E}[k]; res += [(f"wrong address, {what}: a fault in our data", (K, q) in at(a)), (f"the same in a library: it counts", (K, q) in other(b) and any(t == q for t, *_ in b.undecided()))]
    swap = put(1, ("p", 0x48)); swap = swap[:5] + (("p", 0x40),) + swap[6:]; a = run(swap); res += [("two addresses exchanged: both named", {(K, 0x18052), (K, 0x1805E)} <= at(a))]
    res += [("an address of ours with retail's NUMBER leads elsewhere: a fault", (K, 0x18052) in at(run(put(1, ("p", 0x18040 - OR))))),
            ("retail a number, ours an address: a fault in our data", here(at(run(T, put(1, ("w", 0x12345678)))))), ("retail an address, ours a number", here(at(run(put(1, ("w", 0x12345678)))))),
            ("the plain number in front of a right address changed", here(at(run(put(2, ("h", 2)))))), ("the one behind it", here(at(run(put(6, ("h", 8))))))]
    lost = (("w", 6), ("w", 9), ("h", 0), ("p", 0x44)); res += [("a value lost in front of a right address that ends the object stays a FAULT", ("entry missing", 0x18054) in at(run(lost[:1] + (("w", 0),) + lost[2:], lost)) and not here(at(run(lost, lost))))]
    crash = run(T, cut=OR + 0x54); res += [("our section ends inside the table: no crash, and it is told", here(at(crash)) or bool(alone(crash)))]
    over = (0, 4); res += [("an address over the border of two objects, right: nothing", not here(at(run(T, objects=over)))), ("wrong: named, in our data", here(at(run(put(1, ("p", 0x44)), objects=over)))), ("and in a library", here(other(run(put(1, ("p", 0x44)), objects=over, library=True))))]
    for name_, ok in res: bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name_)
    return bad, extra
def main():
    bad = extra = 0
    with tempfile.TemporaryDirectory(dir=L.j("build")) as d:
        program(d, "retail.xbe", 0x12000, 0x18000, 0x19000)
        for what, over, swap, want in CASES:
            program(d, "default.xbe", OT, OR, OD, over, swap, True)
            if want == "number for an address":                                      # its relocation goes too
                b = bytearray(open(os.path.join(d, "game.exe"), "rb").read()); k = b.index(struct.pack("<H", 3 << 12 | (OT + 16 - 0x1000) & 4095), 0x400); b[k:k + 2] = b"\0\0"; open(os.path.join(d, "game.exe"), "wb").write(b)
            s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, {})); s.match = set(RETAIL.values()); s.run(); kinds = {f[0] for f in s.faults + s.known + s.other}; ok = kinds == set() if want is None else want in kinds
            bad += not ok; print("ok  " if ok else "BAD ", what, sorted(kinds), "" if ok else [f"{k} {t:#x} {v:#x} {x}" for k, t, v, x in s.faults + s.other])
        # what is not decided counts, unless a list has the place with a reason
        def small(match, over=(), swap=None, standin=()):
            program(d, "default.xbe", OT, OR, OD, over, swap, True); s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, {})); s.match = match; s.fesl = set(standin); return s.run()
        what, over, swap, _ = next(c for c in CASES if c[3] == "value differs" or c[3] == "number differs")
        clean = small(set(RETAIL.values())).undecided(); open_ = small(set(), over, swap); more = open_.undecided(); p = os.path.join(d, "known.csv")
        rows = {(0x12000, "code: x", ""): 2, (0x13000, "code: x", "a"): 1, (0x13000, "data: y", ""): 1}; put = lambda t: open(p, "w", encoding="utf-8", newline="").write("address,kind,ours,count,reason\n" + t)
        put("0x12000,code: x,,2,\n0x13000,code: x,a,1,\n"); bare = L.known(p); put(",code: x,,,read\n0x12000,code: x,,2,\n0x13000,code: x,a,1,\n"); listed = L.known(p); swapped = {**rows, (0x14000, "code: x", ""): 1}; del swapped[0x13000, "code: x", "a"]
        #
        every = set(RETAIL.values()); end = small(every, {"last value": 0}); wrong = small(every - {RETAIL["start"]}, {"length": 0x41, "value": OD + 8}); right = small(every - {RETAIL["start"]}, {"length": 0x41}); table = RETAIL["cases"] + 16; other = small(every, {"cases": (11, 4, 11, 0)}); has = lambda s, w: sorted((t, o) for t, k, o in s.undecided() if w in k)
        quiet = small(set(), over, swap, set(RETAIL.values()))
        for name, ok in (("the code of a stand-in is no witness, neither for nor against", not quiet.faults and not quiet.known and not quiet.same and not quiet.open), ("the same mistake in a function that is not called a match: no fault, but undecided", bool(open_.known) and not open_.faults and sum(more.values()) > sum(clean.values())),
                ("a place without a reason explains nothing", bare == {} and L.weigh(rows, bare)[0] == rows), ("a place whose kind has a reason does, the other kind still counts", L.weigh(rows, listed) == ({(0x13000, "data: y", ""): 1}, {})),
                ("more at a place than the list has: the rest counts", L.weigh({(0x12000, "code: x", ""): 5}, listed)[0] == {(0x12000, "code: x", ""): 3}),
                ("354: one gone, one new of the same kind and number: the new one counts and is named", L.weigh(swapped, listed) == ({(0x14000, "code: x", ""): 1, (0x13000, "data: y", ""): 1}, {(0x13000, "code: x", "a"): 1})),
                ("354: at a listed place ours names something else than the list says", L.weigh({(0x13000, "code: x", "b"): 1}, listed)[0] == {(0x13000, "code: x", "b"): 1}),
                ("no list at all: everything counts", L.weigh(rows, L.known(os.path.join(d, "none.csv")))[0] == rows),
                ("352: a start value lost at the end of an object is undecided, with its own address", has(end, "ours ends before") == [(0x19008, "")] and not has(right, "ours ends before")),
                ("353: a wrong pointer in an open function is undecided, with its address and what ours names", [o for t, o in has(wrong, "another place")] == ["_dword_19000+0x8"] and not has(right, "another place")),
                ("355: a table of jumps on a multiple of 16 is no function", table not in right.r.size and not any(table <= t < table + 16 for s in (right, wrong) for t, k, o in s.undecided()) and (RETAIL["cases"], OT + 0x200) in right.same),
                ("355: two jumps of such a table exchanged in a function called a match", any(k == "other code in a function called a match" or k == "jump" for k, *_ in other.faults))):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name)
        # only the lists retail's own functions walk are compared as an order; every other row of functions is a table and is compared word by word
        runs = {RETAIL["walk"]: ((0x180A0, 0x180B0),)}; plain = {}
        def lists(over={}, runs_=runs):
            program(d, "default.xbe", OT, OR, OD, over, None, True); s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, {})); s.match = set(RETAIL.values()); s.runs = runs_; s.run(); return s
        say = lambda s: sorted(k for k, *_ in s.faults); ok_ = lists(); lost = lists({"run": (0, "one", "size", 0)}); turn = lists({"run": (0, "two", "one", "size")}); more = lists({"run": ("far", "one", "two", "size")}); table_ = lists({"tables": ("two", "one", "size", "far", "one", "seven", "eight")}); second = lists({"tables": ("one", "two", "size", "one", "far", "seven", "eight")}); number = lists({"tables": ("one", "two", "size", "far", "one", "eight", "seven")}); none = lists(runs_={RETAIL["walk"]: ((0x180A0, 0x180B4),)})
        row = {(p, L.TURNED, n): (1, "read") for p, q, n in turn.turned}; other_ = {(p + 4, k, n): x for (p, k, n), x in row.items()}
        for name, ok in (("the list as in retail: no fault, found, nothing at another turn", not ok_.faults and not ok_.turned and not ok_.unfound and ok_.count["start and end", "verified: the same function at the same turn"] == 3),
                ("a start function missing", say(lost) == ["not run at the start or end"] and not lost.turned), ("one too many", say(more) == ["not run at the start or end"] and not more.turned),
                ("two exchanged: at another turn, a fault without a row", len(turn.turned) == 1 and len(L.turns(turn.turned, {})[0]) == 1), ("with a row for the place it is listed", L.turns(turn.turned, row)[0] == []),
                ("a row for another place does not serve", len(L.turns(turn.turned, other_)[0]) == 1), ("a row serves once", len(L.turns(turn.turned * 2, row)[0]) == 1), ("a row does not excuse a function that is missing", bool(lost.faults) and L.turns(lost.turned, row) == ([], [])),
                ("two entries exchanged in a table whose begin is stored beside another", {t for k, t, *_ in table_.faults} == {0x180B0, 0x180B4}), ("the same in the second table", {t for k, t, *_ in second.faults} == {0x180BC, 0x180C0}),
                ("two functions that differ in a number alone, exchanged in a table", {t for k, t, *_ in number.faults} == {0x180C4, 0x180C8}),
                ("a list that is not found is an incomplete check", len(none.unfound) == 1)):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name)
        # the check of a size in front of a copy, a static that is reached with a negative distance
        def both(shared, over={}):
            program(d, "retail.xbe", 0x12000, 0x18000, 0x19000, shared); program(d, "default.xbe", OT, OR, OD, {**shared, **over}, None, True); s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, {})); s.match = set(RETAIL.values()); s.runs = runs; return s.run()
        crossed = {"tables": ("one", "two", "size", "far", "one", "eight", "seven")}; apart = {"next": OD + 0x1A0}; cut = lambda s: "object cut up" in say(s)
        for what in ("number", "call", "place", "nothing"):
            one_, two_ = both({"sisters": what}), both({"sisters": what}, crossed); ok = not one_.faults and ({t for k, t, *_ in two_.faults} >= {0x180C4, 0x180C8} if what != "nothing" else not two_.faults); bad += not ok; extra += 1
            print("ok  " if ok else "BAD ", f"380: two functions that differ in: {what}; exchanged in a table that alone leads to them", "" if ok else (one_.faults, two_.faults))
        for name, ok in (("a size of 16 handed to a copy of 36 behind its check: the object ends at 16", not cut(both({}, apart))), ("the size is what the check asks for: 36 bytes", cut(both({"asked": 36}, apart))),
                ("the size is no constant", cut(both({"asked": 0}, apart))), ("no check in front of the copy", cut(both({"check": False}, apart))), ("nothing apart: no fault", not both({"asked": 36}).faults)):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name)
        # equal tables that retail has once;
        split = {"again": OR + 0xD8, "copy": ("one", 0)}; where = lambda s: {t for k, t, *_ in s.faults}; T_ = {RETAIL["holder"] + 8}
        def tables(over, together=(0x180D0,)):
            program(d, "retail.xbe", 0x12000, 0x18000, 0x19000); program(d, "default.xbe", OT, OR, OD, {**split, **over}, None, True); s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, {})); s.match = set(RETAIL.values()); s.runs = runs; s.together = together; return s.run()
        said = tables({})
        for name, ok in (("two equal tables where retail has one, at a listed place: explained, on a line of its own", not said.faults and said.count["map", "explained: a table that retail's linker laid together"] == 1),
                ("the same at a place that is not listed", bool(tables({}, ()).faults)), ("another entry in one of them", bool(tables({"copy": ("two", 0)}).faults)), ("a second entry", bool(tables({"copy": ("one", "two")}).faults)),
                ("a table without a name on record", bool(tables({"copy name": "_nobody"}).faults)),
                ("382: a constant in a section with code, twice in ours, the second with another content behind what reads as an instruction", any(RETAIL["holder"] <= t < RETAIL["holder"] + 0x40 for t in where(both({}, {"fixed 2": OD + 0x1010, "constants": b"\xc3\x11\x22\x33".ljust(16, b"\0") + b"\xc3\x44\x55\x66"}))))):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name)
        import types
        def ring(first):                                                             # retail 1 calls 2 and holds 7, 2 calls 1; ours 11 calls 12 and holds 8, 12 calls 11
            rows = {(1, 11): [(0, 0, "rel", 2, 12, False), (4, 4, "imm", 7, 8, False)], (2, 12): [(0, 0, "rel", 1, 11, False)]}; s = types.SimpleNamespace(copies={}, r=types.SimpleNamespace(inside=lambda t, x: False, size={1: 9, 2: 9}), walk=lambda t, v: (rows[t, v], True), expected=lambda y: {11: {5}, 12: {6}}.get(y, set()), constant=lambda x, y: False, equal_code=lambda a, b: False, home={}, owned={}, at_name={})
            s.agrees = lambda x, y: L.Audit.agrees(s, x, y)
            s.copy = lambda t, v: L.Audit.copy(s, t, v); return [s.copy(*q) for q in (first, (1, 11), (2, 12))]
        ok = ring((1, 11)) == [False] * 3 and ring((2, 12)) == [False] * 3; bad += not ok; extra += 1; print("ok  " if ok else "BAD ", "383: two functions that call each other, the first with another number: no copies, whichever is asked first")
        # what only the start functions and their exit functions name
        boots = {"run": ("boot", "boot2", "size", 0)}; row_ = "declaration: named by a start function only"
        ok_ = both(boots); short = both({**boots, "read": "tags"}, {"tag 2": OD + 0x16C})
        for name, ok in (("start functions without a name: paired by their turn, their exit functions with them, places on a line of their own", not ok_.faults and {RETAIL[n] for n in NAMELESS} <= ok_.begun and ok_.count["map", row_] == 4),
                ("a text of theirs changed", bool(both(boots, {"texts": b"AUTX\0\0\0\0PING\0\0\0\0"}).faults)), ("another number", say(both(boots, {"code": 9})) != []),
                ("what two of equal code name exchanged, another function names one of them", bool(both({**boots, "read": "tags"}, {"tag": OD + 0x170, "tag 2": OD + 0x160}).faults)),
                ("an object one word shorter, another behind it", bool(short.faults)), ("their exit functions exchanged", bool(both(boots, {"bye": "bye2", "bye 2": "bye"}).faults)),
                ("at another turn: not paired this way", not {RETAIL["boot"], RETAIL["boot2"]} <= both(boots, {"run": ("boot2", "boot", "size", 0)}).begun)):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name)
        through = both({**boots, "read": "through"}); known_ = both({**boots, "read": "through"}); known_.begun -= {RETAIL["boot"]}; known_.count.clear(); known_.one_map()
        for name, ok in (("412: a pointer that a start function names, and the object only it leads to: both on that line", not through.faults and through.count["map", row_] == ok_.count["map", row_] + 2 == 6), ("the same when the naming function is no start function: both leave it, and its tag", known_.count["map", row_] == 3)):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name, "" if ok else (through.count["map", row_], known_.count["map", row_]))
        # a start function that ours leaves out
        def without(shared, standin=(), gone=("boot", 0, "size", 0), ours_={}):
            program(d, "retail.xbe", 0x12000, 0x18000, 0x19000, {**boots, **shared}); program(d, "default.xbe", OT, OR, OD, {**boots, **shared, "run": gone, **ours_}, None, True); s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, {})); s.match = set(RETAIL.values()); s.fesl = {RETAIL[n] for n in standin}; s.runs = runs
            return [x[3] for x in s.run().faults if x[0] == "not run at the start or end"], s.count["start and end", "explained: only for functions that ours has not"]
        for name, ok in (("415: left out, nobody reads its place by name, ours has it by a name on record", without({"tag name": True})[0] != []), ("ours has it because a word of data leads to it", any("is left out, though ours has" in x for x in without({"read": "listed"})[0])),
                ("another function reads it", without({"read": "tags"})[0] != []), ("ours has nothing of it: explained, and counted so", without({}) == ([], 1)), ("one of FESL where the stand-in answers: explained, though the place is there", without({"read": "listed"}, ("boot2", "bye2")) == ([], 1)),
                ("the other one left out, of which ours has nothing", without({"tag name": True}, gone=(0, "boot2", "size", 0)) == ([], 1)), ("nothing left out: nothing", without({"read": "listed"}, gone=boots["run"]) == ([], 0))):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name)
        # "boot" is the function that sets the cookie, data + 12 the cookie, "reader" a function of the C library
        def cookie(ours_={}, fesl={1, 2}, function="boot", value=0):
            shared = {**boots, "read": "tags"}; program(d, "retail.xbe", 0x12000, 0x18000, 0x19000, {**shared, "tag": 0x1900C})
            program(d, "default.xbe", OT, OR, OD, {**shared, "tag": OD + 12, "run": (0, "boot2", "size", 0), "drop": ("boot", "bye"), "extra": {OD + 12: "___security_cookie"}, "files": {f"_sub_{RETAIL['reader']:X}": "libc:trnsctrl.obj"}, **ours_}, None, True)
            s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, {"security_cookie": 0x1900C})); s.match = set(RETAIL.values()); s.runs = runs; s.third = {1, 2}; s.fesl = fesl; s.cookie = (RETAIL[function], 0x180A0, 0x1900C, value); s.run()
            return len(s.here), sum(x[0] == "not run at the start or end" for x in s.faults), s.count["start and end", "not run here, but by the original"]
        for name, ok in (("PX: all four conditions hold: a line of its own, no fault", cookie() == (1, 0, 1)), ("the check of the cookie is in ours", cookie({"extra": {OD + 12: "___security_cookie", OD + 0x1D0: "@__security_check_cookie@4"}}) == (0, 1, 0)),
                ("a reader that is no function of the C library", cookie({"files": {}}) == (0, 1, 0)), ("a reader in another library", cookie({"files": {f"_sub_{RETAIL['reader']:X}": "xonlines:logon.obj"}}) == (0, 1, 0)), ("another start value in ours", cookie({"cookie value": 5}) == (0, 1, 0)),
                ("src/fesl answers for one function", cookie(fesl={1}) == (0, 1, 0)), ("another start function left out whose place ours has", cookie(function="boot2") == (0, 1, 0)), ("the function itself is in ours, but not in the list", cookie({"extra": {OD + 12: "___security_cookie", OT + 0x40 * ORDER.index("boot"): "___security_init_cookie"}}) == (0, 1, 0))):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name)
        def beside_library(written):
            program(d, "retail.xbe", 0x12000, 0x18000, 0x19000, boots); at = program(d, "default.xbe", OT, OR, OD, {**boots, "run": ("boot", "one", "size", 0)}, None, True); s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, {})); s.match = set(); s.runs = runs; s.written = written; s.o.lib = {OT + 0x40 * ORDER.index("one")}; s.run()
            return sum(x[0] == "not run at the start or end" for x in s.faults), s.count["start and end", "explained: library, other version"]
        ok = beside_library({RETAIL["boot2"]})[1] == 0 and beside_library(set())[1] == 1; bad += not ok; extra += 1; print("ok  " if ok else "BAD ", "415: a start function of ours is not let off as a library's in another version because ours runs one of a library there", "" if ok else (beside_library({RETAIL["boot2"]}), beside_library(set())))
        # sisters that differ only in a static
        still = {"sisters": "static"}; unsure = lambda s: {t for t, k, o in s.undecided() if "what it names is not known" in k}; two = {0x180C4, 0x180C8}; at_ = lambda s: {t for k, t, *_ in s.faults}
        name = lambda n: struct.pack("<II", 0, n); names = b"_sub_12040\0_quiet$S12\0_quiet2\0_$E1\0"; o_ = os.path.join(d, "a.obj"); full = b"here\\src\\src\\fesl\\x.cpp"; aux = -(-len(full) // 18)
        def with_file(claim, twice=False, over=crossed):
            """the same with an object that says from which source it is and has the two statics at 140h and 150h of its section, which begins at data + 40h"""
            program(d, "retail.xbe", 0x12000, 0x18000, 0x19000, still); program(d, "default.xbe", OT, OR, OD, {**still, **over}, None, True); sec = lambda n, size, raw, rel, many: struct.pack("<8s6IHHI", n, 0, 0, size, raw, rel, 0, many, 0, 0)
            sym = b".file\0\0\0" + struct.pack("<IhHBB", 0, -2, 0, 103, aux) + full.ljust(18 * aux, b"\0") + name(4) + struct.pack("<IhHBB", 0, 1, 32, 2, 0) + name(15) + struct.pack("<IhHBB", 0x140, 2, 0, 3, 0) + name(15 if twice else 26) + struct.pack("<IhHBB", 0x150, 2, 0, 3, 0) + b"$S1\0\0\0\0\0" + struct.pack("<IhHBB", 8, 2, 0, 3, 0) + name(34) + struct.pack("<IhHBB", 0x108, 2, 0, 3, 0)
            body = b"\xa1" + W(0) + b"\xc3\0\0" + W(1, 1 + aux + 3) + struct.pack("<H", 6) + b"\0" * 0x200; open(o_, "wb").write(struct.pack("<HHIIIHH", 0x14C, 2, 0, 100 + len(body), 1 + aux + 5, 0, 0) + sec(b".text", 8, 100, 108, 1) + sec(b".data", 0x200, 118, 0, 0) + body + sym + W(4 + len(names)) + names)
            open(os.path.join(d, "link.rsp"), "w").write(f'"{o_}"\n'); s = L.Audit(L.Retail(os.path.join(d, "retail.xbe"), SIZES), L.Ours(d, claim)); s.match = set(RETAIL.values()); s.runs = runs; return s.run()
        rec = {"src/fesl/x.cpp:quiet": 0x19180, "src/fesl/x.cpp:quiet2": 0x19190}; other = {k.replace("fesl/x", "a/x"): v for k, v in rec.items()}; right_, wrong_, far_, twice_ = with_file(rec, over={}), with_file(rec), with_file(other), with_file(rec, True)
        home_ = both({**still, "read": "quiet"}, crossed); asks = L.Audit.agrees; L.Audit.agrees = lambda s, x, y: None if x in (0x19180, 0x19190) else asks(s, x, y)      # as if nothing showed the two
        bare_ = both(still, crossed); L.Audit.agrees = asks; dark = types.SimpleNamespace(expected=lambda y: set(), constant=lambda x, y: False, home={}, owned={}, at_name={}, r=types.SimpleNamespace(size={})); shown = types.SimpleNamespace(**{**vars(dark), "home": {5: 6}, "owned": {6: {5}}})
        for name_, ok in (("410: a static with a row for its file, exchanged with its sister's", at_(wrong_) >= two), ("true: no fault, nothing unknown", not right_.faults and not unsure(right_)), ("rows for a file of the same name in another folder give no address; the map tells it all the same", not far_.o.filed and at_(far_) >= two),
                ("a name that fits two places gives none", twice_.o.twofold == ["src/fesl/x.cpp:quiet"] and not twice_.o.filed.get("src/fesl/x.cpp:quiet2")), ("a static without a row, whose place another function shows", at_(home_) >= two), ("a static that nothing shows: undecided, by place, neither explained nor a fault", unsure(bare_) >= two and not at_(bare_) & two),
                ("without a name on record and without a home: neither yes nor no", [asks(dark, 5, 6), asks(shown, 5, 6), asks(shown, 5, 7), asks(shown, 4, 6)] == [None, True, False, False]), ("a start function is not paired by our name for it", not with_file({**rec, "src/fesl/x.cpp:$E1": 0x19148}, over={}).o.filed.get("src/fesl/x.cpp:$E1")), ("the same as it is: nothing", not both(still).faults and not unsure(both(still)))):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name_)
        # an index base in front of its own table, inside another one
        def bases(pairs, late):
            s = types.SimpleNamespace(same={}, open={}, late=[(x, y, 1, 1, False, 9, "idx") for x, y in late], pair={t: {v: [((0, 0), False)]} for t, v in pairs}, at_name={}, r=types.SimpleNamespace(data=lambda a: True), expected=lambda y: set(), added=[]); s.add = lambda x, y, *_: s.added.append((x, y)); L.Audit.outside(s); return s.added
        apart_ = ((0x100, 0x1100), (0x120, 0x1120), (0x140, 0x1138))
        for name_, ok in (("a base inside another table, as far from ours as a table close by: no sight of that place", bases(apart_, [(0x110, 0x1108)]) == []), ("the place in front is known by an index alone", bases(((0x120, 0x1120), (0x140, 0x1138)), [(0x100, 0x1100), (0x110, 0x1108)]) == [(0x100, 0x1100)]), ("the same where the places round it agree with it", bases(apart_, [(0x110, 0x1110)]) == [(0x110, 0x1110)]),
                ("where no place close by lies as far away: a sight, and so told", bases(apart_, [(0x110, 0x1104)]) == [(0x110, 0x1104)]), ("where the places round it do not agree", bases(((0x100, 0x1100), (0x120, 0x1118), (0x140, 0x1138)), [(0x110, 0x1108)]) == [(0x110, 0x1108)])):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name_)
        # rows of gaps by their range, rows in functions by their state
        g = "data: without a partner, named by no code"; k1, k2 = (0x100, g, ""), (0x104, g, ""); lst = {k1: (4, "read")}; till = {k1: 0x110}; line = (0x200, "code: line without a partner", "")
        for name_, ok in (("a part of a listed gap passes", L.weigh({k2: 3}, lst, {k2[:2]: 0x110}, till)[0] == {}), ("a byte behind it does not", L.weigh({k2: 3}, lst, {k2[:2]: 0x111}, till)[0] == {k2: 3}), ("nor one in front", L.weigh({(0xFC, g, ""): 2}, lst, {(0xFC, g): 0x104}, till)[0] != {}),
                ("nor two rows together", L.weigh({k1: 8}, {k1: (4, "read"), (0x110, g, ""): (4, "read")}, {k1[:2]: 0x120}, {k1: 0x110, (0x110, g, ""): 0x120})[0] == {k1: 8}), ("nor a row of another kind", L.weigh({(0x104, g + "x", ""): 3}, lst, {(0x104, g + "x"): 0x110}, till)[0] != {}),
                ("a row in an open function serves with its very number", L.weigh({line: 2}, {line: (2, "read")}, state=lambda a: "open")[0] == {}), ("fewer are told", L.weigh({line: 1}, {line: (2, "read")}, state=lambda a: "open")[0] == {line: 1}), ("it serves no function that matches", L.weigh({line: 2}, {line: (2, "read")}, state=lambda a: "match")[0] == {line: 2})):
            bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name_)
        bad, extra = unaligned(d, bad, extra)
        both({}); name = lambda n: struct.pack("<II", 0, n); names = b"_sub_12040\0_quiet\0"; o_ = os.path.join(d, "a.obj")
        sec = lambda n, size, raw, rel, many: struct.pack("<8s6IHHI", n, 0, 0, size, raw, rel, 0, many, 0, 0); body = b"\xa1" + W(0xFFFFFFFC) + b"\xc3\0\0" + W(0, 1) + struct.pack("<H", 6) + b"\0" * 16
        open(o_, "wb").write(struct.pack("<HHIIIHH", 0x14C, 2, 0, 100 + len(body), 2, 0, 0) + sec(b".text", 8, 100, 108, 1) + sec(b".data", 16, 118, 0, 0) + body.replace(W(0, 1), W(1, 1)) + name(4) + struct.pack("<IhHBB", 0, 1, 32, 2, 0) + name(15) + struct.pack("<IhHBB", 8, 2, 0, 3, 0) + W(4 + len(names)) + names)
        open(os.path.join(d, "link.rsp"), "w").write(f'"{o_}"\n'); got = [v for v, n in L.Ours(d, {}).sym.items() if "_quiet" in n]; ok = got == [OD + 0x4C]; bad += not ok; extra += 1; print("ok  " if ok else "BAD ", "a static behind a reference with a negative distance has its place", "" if ok else [hex(v) for v in got])
    import types; one = lambda names: L.label(types.SimpleNamespace(places=[0x100], sym={0x100: names}), 0x10A)      # seen once: the map printed two labels of one address in the other order, and a listed place counted as a new one
    if [one(["$L2", "$L1"]), one(["$L1", "$L2"]), one(["name", "$L1"])] != ["$L1+0xa", "$L1+0xa", "name+0xa"]: bad += 1; print("FAIL the order of labels at one address")
    import slots, subprocess                                                         # one memory-heavy job at a time, with room enough (2026-12-27)
    me = [sys.executable, "-I", "-c", f"import sys; sys.path.insert(0, {os.path.dirname(os.path.abspath(__file__))!r}); import slots; slots.heavy(*eval(sys.argv[1]), name='test.bigmem'); print('ran')"]; ask = lambda x: subprocess.run([*me, x], capture_output=True, text=True); h = slots.lock("test.bigmem", 0)
    second = ask("(.02, 0)"); slots.unlock(h); after = ask("(.02, 0)"); little = ask("(.02, 1 << 60)")
    for name_, ok in (("a second memory-heavy job does not start beside the first", second.returncode == 2 and "ran" not in second.stdout), ("it does when the first has ended", after.returncode == 0 and "ran" in after.stdout), ("nor with too little memory free: INCOMPLETE", little.returncode == 2 and "ran" not in little.stdout)): bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name_)
    import sdk, contextlib, io                                                       # the one SDK: checked by its files, and written down with what is made from it
    with tempfile.TemporaryDirectory(dir=L.j("build")) as d2:
        f = lambda *x: os.path.join(d2, *x); os.makedirs(f("k", "lib")); os.makedirs(f("k", "include")); open(f("k", "lib", "a.lib"), "wb").write(b"one"); open(f("k", "include", "a.h"), "w").write("x"); w = {"lib/a.lib": sdk.digest(f("k", "lib", "a.lib")), "include": sdk.headers(f("k"))}
        fits = sdk.odd(f("k"), w); open(f("k", "include", "b.h"), "w").write("y"); header = sdk.odd(f("k"), w); os.remove(f("k", "include", "b.h")); open(f("k", "lib", "a.lib"), "wb").write(b"two"); changed = sdk.odd(f("k"), w); os.remove(f("k", "lib", "a.lib")); lost = sdk.odd(f("k"), w)
        j_ = sdk.j; sdk.j = lambda *x: f(*x); os.makedirs(f("build")); none = sdk.made_for(); sdk.label("being made"); half = sdk.made_for(); sdk.label(sdk.NAME); done = sdk.made_for(); sdk.j = j_; real = sdk.table()
        def whole(right, made):
            """does the whole tool refuse before it audits anything?"""
            was = L.right_libraries, L.libraries, sdk.made_for, L.Image, sys.argv, os.path.exists; L.right_libraries = lambda i: right; L.libraries = lambda i: {}; L.Image = lambda p: None; sdk.made_for = lambda: made; sys.argv = ["linkaudit.py", d2]; os.path.exists = lambda p: True
            try:
                with contextlib.redirect_stdout(io.StringIO()) as o: L.main()
            except SystemExit as e: return e.code == 2 and "INCOMPLETE" in o.getvalue()
            except Exception: return False
            finally: L.right_libraries, L.libraries, sdk.made_for, L.Image, sys.argv, os.path.exists = was
            return False
        for name_, ok in (("the SDK fits only when every file does", [fits, header, changed, lost] == [[], ["include"], ["lib/a.lib"], ["lib/a.lib"]]), ("the names of the libraries say for which SDK they were made; without a word: unknown, and half made is nothing", [none, half, done] == ["unknown", "being made", sdk.NAME]),
                ("the table names compiler, linker, imagebld, headers and every library of a link", {"include", "bin/imagebld.exe", "bin/vc71/C2.Dll", "bin/vc71/Link.Exe"} <= real.keys() and {f"lib/{x}.lib" for x in ("xapilib", "d3d8", "xgraphics", "dsound", "xonlines", "xvoice", "xmv", "libc", "xboxkrnl")} <= real.keys()),
                ("names made for another SDK: INCOMPLETE, nothing is audited", whole(True, "5849.1") and whole(True, "unknown") and whole(True, "being made")), ("a program with other libraries: the same", whole(False, sdk.NAME)), ("both right: the tool goes on", not whole(True, sdk.NAME))): bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name_)
    was = L.libraries; L.libraries = lambda i: i; res = [L.right_libraries(v) for v in (dict(D3D8=15, XONLINES=15, XGRAPHC=9, XMV=1), dict(D3D8=1, XONLINES=1), dict(D3D8=15, XONLINES=1), dict(D3D8=7), dict(XMV=1))]; L.libraries = was; ok = res == [True, False, False, False, False]; bad += not ok; extra += 1; print("ok  " if ok else "BAD ", "older libraries, a mixture, an unknown revision or none at all are not those of the list")
    got = L.lengths({0x1000: 0x40, 0x1060: 8}, {0x1000: 0x40}, [dict(address=a, size=z) for a, z in (("0x1000", "48"), ("0x1010", "8"), ("0x1048", "10"), ("0x1060", "12"))])
    fill = lambda a, n: bytes(0xCC if x < 0x1090 or x > 0x1095 else 0x55 for x in range(a, a + n)); two = [dict(address="0x1048", size="10"), dict(address="0x1080", size="8")]
    ok = got == {0x1048: 10} and L.lengths({0x1000: 0x40, 0x10A0: 8}, {0x1000: 0x40}, two, fill) == {0x1048: 10} and L.lengths({0x1000: 0x40, 0x10A0: 8}, {0x1000: 0x40}, two[:1] + [dict(two[1], size="22")], fill) == {0x1048: 10, 0x1080: 22}; bad += not ok; extra += 1; print("ok  " if ok else "BAD ", "a matching function without a start here is compared with the length of the baseline; one that has a start, or lies inside a listed function, is not taken, nor a length with code behind it")
    ro = W(0xFFFFFFFF, 0x5000, 0, 0x5008, 0x19930520, 2, 0x9000, 0, 0x19930521, 1, 0x9000); text = b"\x8d\x4d\xe4\xe9" + W(0) + b"\x8d\x4d\xcc\xe9" + W(0) + b"\xb8" + W(0x9010) + b"\xe9" + W(0) + b"\xb8" + W(0x9020) + b"\xe9" + W(0)
    over = b"\x85\xc0\x74\x08\x8d\x4d\xe4\xe9" + W(0x20000) + b"\xc3"      # test, je over the jmp, lea, jmp, ret
    for name_, ok in (("a piece under a condition ends behind the ret it jumps to", L.exceptions(over + b"\xcc" * 8, 0x5000, W(0xFFFFFFFF, 0x5000, 0x19930520, 1, 0x9000), 0x9000) == {0x5000: 13}), ("the pieces of a function with exceptions and its handler are found by the records of the program; what names no record is no handler", L.exceptions(text, 0x5000, ro, 0x9000) == {0x5000: 8, 0x5008: 8, 0x5010: 10}),
                      ("the linker's record for the debugger is known by its form", L.debug_record(b"RSDS" + bytes(range(1, 21)) + b"here.pdb\0\0\0") == 33 and not L.debug_record(b"RSDS" + bytes(range(1, 21)) + b"here.exe\0") and not L.debug_record(b"RSDS" + bytes(range(1, 21)) + b"here.pdb\0\0\7"))): bad += not ok; extra += 1; print("ok  " if ok else "BAD ", name_)
    extra += 1; print(f"{len(CASES) + extra - bad} of {len(CASES) + extra}"); import verdict; return verdict.close(bad)
if __name__ == "__main__": sys.exit(main())
