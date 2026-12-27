"""The network library FESL: what is written, and which part of it a build takes from src/fesl instead of the stand-in.

usage: python tools/fesl.py              progress: functions and bytes, System Link by file, the borders to the stand-in. Never mixed with the game's figures
       python tools/fesl.py --list       the same as one line for each function: address, bytes, state, System Link, file, class
       python tools/fesl.py --open FILE  what is not written of one file (a name of the column "file"), in the order of addresses

States: matching / not counted (config/not_counted.csv: the maintainer's decision) / written (does not match) / stand-in (standins/fesl answers in its place; counted as missing) / missing.
config/fesl.csv: every function, its file and class (names in brackets are guesses), whether System Link runs it, and what it needs: calls, jumps, addresses handed over, every place of a
table it names, the start function of an object it names (read from the original). config/fesl_borders.csv: what the stand-in answers, in groups that share a state.

HOW A BUILD MIXES (tools/link.py --fesl-mixed). A border goes over to src/fesl as a whole: when all its functions MATCH and all they need, up to the next border, and the borders
in its column "after" have gone over. So a class goes over with all places of its tables, and such a build has no place that leads nowhere. Until then the stand-in answers and the
written functions of it are not linked. --fesl-stops BORDER,.. takes a border over before that, for trying it out: each function that is missing is a stop with its name
(`mov eax, ADDRESS / int 3 / jmp`), never a silent answer; such a build is no offline build."""
import csv, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check as C, coverage
STAND_IN = C.j("standins", "fesl", "fesl_offline.cpp"); LISTS = [C.j("config", f) for f in ("fesl.csv", "fesl_borders.csv")]

def table(p=None):
    """{address: row}, needs as a set of addresses"""
    out = {}
    for r in csv.DictReader(open(p or LISTS[0], encoding="utf-8", newline="")): out[int(r["address"], 16)] = {**r, "size": int(r["size"]), "needs": {int(x, 16) for x in r["needs"].split()}}
    return out
def borders(p=None):
    """{border: (addresses, borders it comes after, classes)}"""
    return {r["border"]: ({int(x, 16) for x in r["addresses"].split()}, r["after"].split(), r["classes"].split()) for r in csv.DictReader(open(p or LISTS[1], encoding="utf-8", newline=""))}

def reach(border, t, b):
    """all functions a border needs, up to the next one"""
    other = {a for k, x in b.items() if k != border for a in x[0]}; seen = set(b[border][0]); todo = list(seen)
    while todo:
        for x in t[todo.pop()]["needs"] - seen - other: seen.add(x); todo.append(x)
    return seen
def over(written, t, b, forced=()):
    """the borders that src/fesl answers, in the order they go over; written: addresses"""
    out = [k for k in b if k in forced]; more = True
    while more:
        new = [k for k in b if k not in out and set(b[k][1]) <= set(out) and reach(k, t, b) <= written]; out += new; more = bool(new)
    return out
def place(addr, name):
    """the address of a linker's name, also of one that carries its convention (_sub_3C4720@4)"""
    n = name.lstrip("_"); a = C.lookup(addr, n); return C.lookup(addr, re.sub(r"@\d+$", "", n)) if a is None else a
CLASS = re.compile(r"\?(?:\?_?[0-9A-Z](\w+)|\w+@(\w+))@@")      # ??0Class@@.., ??_7Class@@.., ?method@Class@@..
def in_turn(files, addr):
    """files of src/fesl in the order in which the original linked them, as its start functions tell it (rows FILE:$E..): the linker lists these in the order of the objects. Files without one say nothing about it and stand behind, as they came"""
    first = {}
    for n, a in addr.items():
        f, c, x = n.partition(":$E")
        if c: first[f] = min(a, first.get(f, a))
    return sorted(files, key=lambda f: first.get(f, 1 << 32))
def owner(name, addr, b):
    """the border a name belongs to: by its address, else by its class; None: to none. A function of FESL that stands in no border decides nothing: it is only what some border needs"""
    a = place(addr, name); k = next((k for k, x in b.items() if a in x[0]), None); m = CLASS.match(name)
    if not k and a is not None and any(x <= a < y for x, y, _ in coverage.THIRD): return None
    return k or next((k for k, x in b.items() if m and (m[1] or m[2]) in x[2]), None)

# ---- objects ----
def symbols(d):
    """[(index, name, value, section, type, class, number of further entries)] of an object"""
    sp, n = struct.unpack_from("<II", d, 8); strs = sp + n * 18; i = 0; out = []
    while i < n:
        e, v, sc, typ, cls, aux = struct.unpack_from("<8sIhHBB", d, sp + i * 18)
        if e[:4] == b"\0" * 4: o = strs + struct.unpack("<I", e[4:])[0]; e = d[o:d.index(b"\0", o)]
        out.append((i, e.rstrip(b"\0").decode("latin1"), v, sc, typ, cls, aux)); i += 1 + aux
    return out
MADE = ("??_C@", "__real@", "__xmm@")
def defined(d): return {n for _, n, v, sc, _, c, _ in symbols(d) if c == 2 and (sc > 0 or v and not sc) and not n.startswith(MADE)}      # no section but a size: a variable of C without a value
def asked(d): return {n for _, n, v, sc, _, c, _ in symbols(d) if c == 2 and sc == 0 and not v}
def loose(d):
    """names of which the linker takes any copy (COMDAT selection 2 and above): a second one is no fault"""
    _, ns, _, sp, _, opt, _ = struct.unpack_from("<HHIIIHH", d); sel = {}
    for i, n, v, sc, typ, c, aux in symbols(d):
        if c == 3 and aux and 0 < sc <= ns and sc not in sel and struct.unpack_from("<I", d, 20 + opt + (sc - 1) * 40 + 36)[0] & 0x1000: sel[sc] = d[sp + (i + 1) * 18 + 14]
    return {n for _, n, v, sc, _, c, _ in symbols(d) if c == 2 and sel.get(sc, 0) >= 2}
def give_up(d, names, mark):
    """the object d without its claim to these names: each definition stands under MARK + name, and everything in the object that used it asks for the name outside"""
    if not names: return bytes(d)
    d = bytearray(d); sp, n = struct.unpack_from("<II", d, 8); strs = sp + n * 18; size = struct.unpack_from("<I", d, strs)[0]; tail = bytearray(d[strs + 4:strs + size]); more = bytearray(); new = {}; table = bytearray(d[sp:strs])
    def text(s): o = len(tail) + 4; tail.extend(s.encode("latin1") + b"\0"); return struct.pack("<II", 0, o)
    for i, name, v, sc, typ, c, aux in symbols(d):
        if c != 2 or sc <= 0 or name not in names: continue
        table[i * 18:i * 18 + 8] = text(mark + name); new[i] = n + len(more) // 18; more += text(name) + struct.pack("<IhHBB", 0, 0, typ, 2, 0)
    if strs + size != len(d): raise ValueError("something stands behind the names of the object")
    _, ns, _, _, _, opt, _ = struct.unpack_from("<HHIIIHH", d)
    for k in range(ns):
        h = struct.unpack_from("<8s6IHHI", d, 20 + opt + k * 40); many = h[7]
        if h[9] & 0x1000000: many = struct.unpack_from("<I", d, h[5])[0]
        for r in range(1 if h[9] & 0x1000000 else 0, many):
            i = struct.unpack_from("<I", d, h[5] + r * 10 + 4)[0]
            if i in new: struct.pack_into("<I", d, h[5] + r * 10 + 4, new[i])
    struct.pack_into("<I", d, 12, n + len(more) // 18); return bytes(d[:sp] + table + more + struct.pack("<I", len(tail) + 4) + tail)

def stop(address): return b"\xB8" + struct.pack("<I", address) + b"\xCC\xEB\xFD" + b"\xCC" * 8      # mov eax, address; int 3; back to the int 3
def mix(sources, stand_in, addr, t, b, where, sure, forced=()):
    """what a build takes. sources: {file of src/fesl: its object as bytes}, stand_in: bytes, where: {address: file} of all that is written there, sure: the addresses among them that match. Returns (borders gone over, {file: bytes} to link, the stand-in as
    bytes, names that both define and no border owns)"""
    has = {f: defined(d) for f, d in sources.items()}; gone = over(set(where) & set(sure), t, b, forced); live = set().union(*(reach(k, t, b) for k in gone)) if gone else set()
    use = sorted({where[x] for x in live if x in where}); mine = set().union(*(has[f] for f in use)) if use else set(); theirs = defined(stand_in); free = loose(stand_in).intersection(*(loose(sources[f]) | (theirs - has[f]) for f in use)) if use else set()
    odd = sorted(n for n in theirs & mine if owner(n, addr, b) is None and n not in free)
    away = {n for n in theirs if owner(n, addr, b) in gone and (n in mine or place(addr, n) is not None)}
    stay = {n for n in mine if owner(n, addr, b) not in gone + [None]}
    return gone, {f: give_up(sources[f], has[f] & stay, "not_yet_") for f in use}, give_up(stand_in, away, "stand_in_"), odd

# ---- progress ----
STATES = ("matching", "not counted", "written", "stand-in", "missing")
def by_word(s, listed):
    """the states for the count: what the user has taken out of it (config/not_counted.csv) is no match. A build asks states() itself: the bytes are right and it links them"""
    return {a: "not counted" if a in listed and k in ("matching", "written") else k for a, k in s.items()}
def states(rows, t, b):
    """{address: state}; rows as from check.check_all, of src/fesl only. A name of the stand-in is never more than "stand-in" """
    held = set().union(*(x[0] for x in b.values())); out = {a: "stand-in" if a in held else "missing" for a in t}
    for r in rows:
        a = r["address"]
        if a in out and r["size"] and r["file"].startswith(coverage.FESL) and r["status"] != "DISCARDED": out[a] = "matching" if r["status"] in ("MATCH", "DUPLICATE", "ALIAS", "SHARED") or out[a] == "matching" else "written"
    return out
def report(s, t, b):
    pc = lambda x, y: f"{100 * x / y:.1f}%" if y else "-"; add = lambda l: (len(l), sum(t[a]["size"] for a in l)); L = []
    def line(name, l):
        w = {k: add([a for a in l if s[a] == k]) for k in STATES}; n, y = add(l); m = w["matching"]; o = [w["stand-in"][i] + w["missing"][i] for i in (0, 1)]
        return f"| {name} | {m[0]:,} of {n:,} ({pc(m[0], n)}) | {m[1]:,} of {y:,} ({pc(m[1], y)}) | {w['written'][0]:,} | {w['written'][1]:,} | {w['not counted'][0]:,} | {w['not counted'][1]:,} | {o[0]:,} | {o[1]:,} |"
    head = lambda x: [f"| {x} | Matching functions | Matching bytes | Written, not matching | Bytes | Written, not counted (the maintainer's decision) | Bytes | Open | Bytes |", "|---|---|---|---|---|---|---|---|---|"]; sl = [a for a in t if t[a]["system_link"] == "yes"]
    L += head("FESL, apart from the game") + [line("**All**", list(t)), line("**System Link**", sl), line("beside it (linked, not run by it)", [a for a in t if t[a]["system_link"] == "linked"]), ""] + head("System Link by file")
    for f in sorted({t[a]["file"] for a in sl}): L.append(line(f, [a for a in sl if t[a]["file"] == f]))
    written = {a for a in t if s[a] in ("matching", "not counted")}; gone = over(written, t, b)
    L += ["", "| Border to the stand-in | It needs | Matching | Bytes open | Open, run by System Link | Bytes | After | Answered by |", "|---|---|---|---|---|---|---|---|"]
    for k, (x, after, _) in b.items(): r = reach(k, t, b); q = r - written; z = [a for a in q if t[a]["system_link"] == "yes"]; L.append(f"| {k} | {len(r)} | {len(r) - len(q)} | {sum(t[a]['size'] for a in q):,} | {len(z)} | {sum(t[a]['size'] for a in z):,} | {' '.join(after)} | {'src/fesl' if k in gone else 'stand-in'} |")
    return "\n".join(L + ["", "Stand-ins are counted as open. What a border needs is an upper bound: every place of every table it names."])

def main(a):
    odd = [x for x in a if x.startswith("-") and x not in ("--list", "--open")]
    if "--help" in a or "-h" in a: print(__doc__); return 0
    if odd or "--open" in a and a[-1] == "--open": print("not known, or without its value:", *odd or ["--open"], "\n" + __doc__); return 2
    t, b = table(), borders(); src = [p for p in C.sources() if C.relative(p).startswith(coverage.FESL)]; rows, problems = C.check_all(src) if src else ([], []); s = by_word(states(rows, t, b), C.not_counted())
    for p in problems: print(*p)
    if "--list" in a: [print(f"{x:#x}", r["size"], s[x], r["system_link"], r["file"], r["class"], sep="\t") for x, r in sorted(t.items())]
    elif "--open" in a: [print(f"{x:#x}", r["size"], s[x], r["system_link"], r["class"], r["table_place"], sep="\t") for x, r in sorted(t.items()) if r["file"] == a[a.index("--open") + 1] and s[x] not in ("matching",)]
    else: print(report(s, t, b))
    return 1 if any(k != "WARNING" for k, _, _ in problems) else 0
if __name__ == "__main__": sys.exit(main(sys.argv[1:]))
