"""Write the start values of the game as an object file, from the user's own orig/default.xbe, at build time.

usage: python tools/gendata.py [--out DIR]      DIR: a folder inside build/ (git-ignored), build/link if none is given. Any other place is refused

This file holds no value of the game: types come from the declarations in src/ and include/ (include/gamedata.h for what only tables lead to), names from
config/symbols*, contents from the user's file. Written: gamedata.obj, words.csv (every word a decision had to be made on), needs.csv (names it asks for).

What is written: what the objects of src/ name and do not define, and what pointers lead to from there; each stretch up to the next known object. The places keep their
distances from each other (.data and .rdata are one block each; in .bss places that src/ owns are cut out), so code that runs over the end of an object finds what stood there. A place that src/ or a library
owns is left 0 in the block, and pointers to it go to the symbol of its owner. Strings and constants that the compiler makes itself stay with the objects of src/; a string that only a table names is written here.

pointer A   the declared type is a pointer and the word holds the start of a function, or a place in a known object or a string
pointer B   no pointer in the type, but the whole column of a table (4 rows or more that are not 0) holds starts of functions, of known objects or of strings
pointer C   read one by one, although the type says a number: config/data_pointers.csv, each with its proof
pointer D   as B, but no start is known where the values lead: all are places of data
number      every other word whose value lies in the program, each with the reason why it is none
undecided   neither: there must be none, or the tool ends with an error
"""
import bisect, collections, csv, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check as C, coverage, analyze as A
j = C.j

class Image:
    def __init__(s, path=None):
        s.d = d = open(path or j("orig", "default.xbe"), "rb").read(); u = lambda o: struct.unpack_from("<I", d, o)[0]; base = u(0x104); s.sections = []
        for i in range(u(0x11C)):
            f, va, vs, raw, rs, nm = struct.unpack_from("<6I", d, u(0x120) - base + i * 56); s.sections.append((d[nm - base:d.index(b"\0", nm - base)].decode(), va, vs, raw, rs))
        s.lo = min(x[1] for x in s.sections); s.hi = max(x[1] + x[2] for x in s.sections)
    def section(s, a): return next((x for x in s.sections if x[1] <= a < x[1] + x[2]), None)
    def read(s, a, n):
        x = s.section(a); o = a - x[1]; b = s.d[x[3] + o:x[3] + min(o + n, x[4])] if o < x[4] else b""; return b + bytes(n - len(b))

def coff(path):
    """(section headers, {index: (name, value, section, type, class)}) of an object"""
    b = open(path, "rb").read(); _, ns, _, sp, nsym, opt, _ = struct.unpack_from("<HHIIIHH", b); strs = sp + nsym * 18; sy = {}; i = 0
    secs = [struct.unpack_from("<8s6IHHI", b, 20 + opt + k * 40) for k in range(ns)]
    while i < nsym:
        n, v, sc, typ, cls, aux = struct.unpack_from("<8sIhHBB", b, sp + i * 18)
        if n[:4] == b"\0" * 4: o = strs + struct.unpack("<I", n[4:])[0]; n = b[o:b.index(b"\0", o)]
        sy[i] = (n.rstrip(b"\0").decode("latin1"), v, sc, typ, cls); i += 1 + aux
    return secs, sy

class Types:
    """which bytes of a type are a pointer (p), a whole number (n), a short one (h), a float (f), a byte (c) or unknown (u: unions, records without a layout)"""
    def __init__(s, unit): s.lay, s.td, s.memo = unit["layouts"], unit["typedefs"], {}
    def of(s, t):
        if t not in s.memo: s.memo[t] = None; s.memo[t] = s.make(t)
        return s.memo[t]
    def make(s, t):
        size, kind = A.shape(t, s.lay, s.td); q = re.sub(r"\b(const|volatile) ?", "", t).strip()
        if kind == "ptr" and size: return b"p" * 4
        m = re.match(r"(.*?) ?((?:\[\d+\])+)$", q) if "(*" not in q else None
        if m:
            n = 1
            for x in re.findall(r"\d+", m[2]): n *= int(x)
            e = s.of(m[1].strip()); return e * n if e else None
        m = re.match(r"(.*\(\*) ?((?:\[\d+\])+)(\).*)$", q)                           # an array of pointers to functions
        if m:
            n = 1
            for x in re.findall(r"\d+", m[2]): n *= int(x)
            return b"p" * 4 * n
        if q in s.td and s.td[q] != q and kind not in ("int", "float"): return s.of(s.td[q])
        if kind == "float": return b"f" * size
        if kind == "int": return (b"c" if size == 1 else b"h" if size == 2 else b"n") * size
        l = s.lay.get(kind) or s.lay.get(re.sub(r"^(struct|union|class) ", "", q))
        if not l or not l[0]: return None
        out = bytearray(b"-" * l[0])
        for off, bit, text in l[2]:
            if "(*" in text: w = b"p" * 4; m = re.search(r"\(\*((?:\[\d+\])+)\)", text); w *= eval("*".join(re.findall(r"\d+", m[1]))) if m else 1
            else: ty = text.rsplit(" ", 1)[0]; w = s.of(ty) if bit < 0 else b"n"
            if not w: w = b"u"
            for i, k in enumerate(w):
                if off + i < len(out): out[off + i] = k if out[off + i] in (45, k) else 117
        last = 117                                                                   # what follows a member of unknown length is unknown too
        return bytes(last if x == 45 else x for x in out)

def exported(path):
    """names a library gives, from its first index"""
    b = open(path, "rb").read(68 + 4); size = int(b[56:66]); b = open(path, "rb").read(68 + size); n = struct.unpack_from(">I", b, 68)[0]
    return {x.decode("latin1") for x in b[72 + 4 * n:68 + size].split(b"\0") if x}
LIBS = ("xapilib", "d3d8", "xgraphics", "dsound", "xonlines", "xvoice", "xmv", "libc", "xboxkrnl")       # libc and not libcmt: doexit, _ioinit, free and 55 more of the original are the bytes of libc only, and _getptd is nowhere. The others by the library versions in the header of the original and the names our objects ask for

def text_at(img, a, limit=4096):
    """length with its end if a string can stand there, else 0"""
    x = img.section(a); b = img.read(a, min(limit, x[1] + x[2] - a)); n = b.find(b"\0")
    return n + 1 if n >= 0 and all(c in (9, 10, 11, 13) or 32 <= c < 256 and c != 127 for c in b[:n]) else 0

class Game:
    """all that is known without a value: who defines which address, which types stand where"""
    def __init__(s, img, fesl=()):
        s.img = img; s.addr = C.load_syms(); s.defs = {}; s.want = collections.defaultdict(set); s.lib = {}; s.users = collections.defaultdict(set); s.literal = {}; s.libnames = set()
        # of FESL only the files a mixed build takes (fesl: their paths); the stand-in answers for the rest
        paths = [p for p in C.sources() if not C.relative(p).replace("\\", "/").startswith("src/fesl/")] + list(fesl); objs = [(p, os.path.join(C.CACHE, "obj", C.stamp_of(p)[:32] + ".obj")) for p in paths]; miss = [C.relative(p) for p, o in objs if not os.path.exists(o)]
        if miss: sys.exit(f"INCOMPLETE: {len(miss)} sources have no object ({miss[0]}); run tools/check.py --all first")
        s.objects = [o for _, o in objs]; defined = set()
        for p, o in objs:
            secs, sy = coff(o); starts = collections.defaultdict(list); own = C.near(s.addr, C.relative(p).replace("\\", "/"))      # a static may stand under its file, "FILE:NAME" (as in check.py,)
            for n, v, sc, t, c in sy.values():
                if sc > 0: starts[sc].append(v)
            for n, v, sc, t, c in sy.values():
                if c not in (2, 3) or n.startswith(".") or n.startswith("$"): continue
                if n.startswith(("??_C@", "__real@", "__xmm@")): continue
                a = C.lookup(own, n.lstrip("_"))
                if sc == 0 and not v: s.want[n].add(C.relative(p)); continue
                size = v if sc == 0 else min([x for x in starts[sc] if x > v] + [secs[sc - 1][3]]) - v
                if c == 2: defined.add(n)
                if a is not None and (a not in s.defs or c == 2): s.defs[a] = (n, size, c == 3, C.relative(p))
        xdk = C.toolchain()[0]; s.libnames = set().union(*(exported(os.path.join(xdk, "lib", l + ".lib")) for l in LIBS)); s.want = {n: f for n, f in s.want.items() if n not in defined}
        for l in open(coverage.library()):                                 # tools/libcheck.py: functions of the libraries, by their bytes
            q = l.split()
            if "CONFLICT" not in l and not q[1].startswith(("??_C@", "__real@")) and int(q[0], 16) not in s.lib: s.lib[int(q[0], 16)] = q[1]
        s.functions = {int(r["address"], 16) for r in csv.DictReader(open(j("config", "functions.csv")))} | set(s.lib)
        s.paint = {}; s.size = {}; s.names = collections.defaultdict(list); s.known = set(); s.kind = {}
        for a in s.defs: s.known.add(a)
        for n in sorted(s.want):
            a = C.lookup(s.addr, n.lstrip("_"))
            if a is None: continue
            s.known.add(a)
            if n in s.libnames: s.lib.setdefault(a, n)                                # the library's own object, not ours to write
            else: s.names[a].append(n)
        us = A.units(paths + [j("include", "gamedata.h")])
        if any(u["errors"] for u in us[-1:]): sys.exit(f"INCOMPLETE: include/gamedata.h: {us[-1]['errors'][:2]}")
        for u in us:
            T = Types(u)
            for name, t, _, _, _, mangled in u["variables"]:                         # a declaration without a use counts as well
                a = C.lookup(s.addr, mangled.lstrip("_")); a = C.lookup(s.addr, name) if a is None else a
                if a is None or not img.section(a) or "(" in t and "(*" not in t: continue
                s.known.add(a); m = re.match(r"(.*?) ?\[\]((?:\[\d+\])*)$", t); mf = re.match(r"(.*\(\*) ?\[\](\).*)$", t)
                if mf: w, open_ = b"p" * 4, True
                elif m: w, open_ = T.of(m[1].strip() + m[2]), True
                else: w, open_ = T.of(t), False
                if not w: continue
                e = T.of(re.sub(r" ?\[\d*\]", "", t, count=1).strip()) if "[" in t and not mf else w
                old = s.paint.get(a)
                if not old or old[1] and not open_ or old[1] == open_ and len(w) > len(old[0]): s.paint[a] = (w, open_, len(e or w), t, name)
                if not open_: s.size[a] = max(s.size.get(a, 0), len(w))
        for u in us[-1:]:
            for name, *_ in u["variables"]:
                a = C.lookup(s.addr, name)
                if a is not None and a not in s.names and a not in s.defs: s.names[a].append("_" + name)
        for x, (n, size, static, f) in list(s.defs.items()):                         # the distance to the next symbol of a section is more than the size of the last one
            if s.size.get(x, size) < size: s.defs[x] = (n, s.size[x], static, f)
        s.starts = sorted(s.known); matched = {int(r["address"], 16) for f in ("matched.csv", "matched_fesl.csv") for r in csv.DictReader(open(j("config", f)))}; ends = set(s.known)
        for o in s.objects:                                                          # where the literals of our own code lie: seen in the functions that match
            for name, code, rels, *_ in C.functions(o):
                va = C.lookup(s.addr, name)
                if va in matched: ends |= {struct.unpack("<I", img.read(va + off, 4))[0] - struct.unpack_from("<I", code, off)[0] for off, x, t in rels if t == 6 and x[0].startswith(("??_C@", "__real@", "__xmm@"))}
        s.ends = sorted(ends)
    def next(s, a): i = bisect.bisect_right(s.ends, a); return s.ends[i] if i < len(s.ends) else 1 << 32
    def before(s, a): i = bisect.bisect_right(s.starts, a); return s.starts[i - 1] if i else None

BLOCKS = (".data", ".bss", ".rdata")
class Data:
    def __init__(s, img, g):
        s.img, s.g = img, g; d = next(x for x in img.sections if x[0] == ".data"); r = next(x for x in img.sections if x[0] == ".rdata")
        s.lo = {".data": d[1], ".bss": d[1] + d[4], ".rdata": r[1]}; s.hi = {".data": d[1] + d[4], ".bss": d[1] + d[2], ".rdata": r[1] + r[2]}
        s.has = {b: bytearray(s.hi[b] - s.lo[b]) for b in BLOCKS}; s.cls = {b: bytearray(b"?" * (s.hi[b] - s.lo[b])) for b in (".data", ".rdata")}
        s.row = {}; s.rel = {}; s.words = []; s.strings = {}; s.queue = []; s.seen = set(); s.outside = {}
        s.proofs = list(csv.DictReader(open(j("config", "data_pointers.csv")))); s.byrecord = {r["object"] for r in s.proofs if C.lookup(g.addr, r["object"]) is None}
        for a in sorted(g.paint):                                                    # types onto places; two types that disagree about a pointer make it unknown
            b = s.block(a)
            if b not in s.cls: continue
            w, open_, row, t, n = g.paint[a]; end = min(g.next(a), s.hi[b]) if open_ else min(a + len(w), s.hi[b]); m = s.cls[b]; o = a - s.lo[b]
            w = (w * ((end - a) // len(w) + 1))[:end - a]
            for i, k in enumerate(w):
                if m[o + i] in (63, 117) or k == 112 and m[o + i] == 110: m[o + i] = k
                if i % 4 == 0 and row > 4: s.row.setdefault(a + i, (a, row, end))
        for n, _ in sorted(g.want.items()):
            a = C.lookup(g.addr, n.lstrip("_"))
            if a is not None and s.block(a) and a not in g.lib: s.add(a)
        while s.queue: s.stretch(s.queue.pop())
        s.numbers()
        m = s.has[".bss"]; s.cuts = []; gone = 0                                     # the zero part: places that nobody here owns are left out, they would only cost memory
        for x in re.finditer(rb"\0{64,}", bytes(m)):
            n = (x.end() - x.start()) // 16 * 16; s.cuts.append((x.start(), x.end(), gone)); gone += n
        s.bss = len(m) - gone
    def packed(s, b, o):
        """offset in the block as written; distances inside a stretch that is written stay, and so does the place within 16 bytes"""
        if b != ".bss": return o
        i = bisect.bisect_right(s.cuts, (o, 1 << 40, 0)) - 1
        if i < 0: return o
        x, y, gone = s.cuts[i]; return o - gone - ((y - x) // 16 * 16 if o >= y else 0)
    def block(s, a): return next((b for b in BLOCKS if s.lo[b] <= a < s.hi[b]), None)
    def add(s, a):
        if a not in s.seen: s.seen.add(a); s.queue.append(a)
    def stretch(s, a):
        """take the place from a to the next known object, or the string there"""
        b = s.block(a)
        if a in s.strings: end = a + s.strings[a]
        elif b == ".rdata" and a in s.g.size: end = a + s.g.size[a]
        else: end = min(max(s.g.next(a), a + s.g.size.get(a, 0)), s.hi[b])
        if a in s.g.defs: a += s.g.defs[a][1]
        m = s.has[b]; own = bytearray(max(end - a, 0))
        i = bisect.bisect_left(s.g.starts, a)
        while i < len(s.g.starts) and s.g.starts[i] < end:
            x = s.g.starts[i]; i += 1
            if x in s.g.defs:
                for k in range(x, min(x + s.g.defs[x][1], end)): own[k - a] = 1
        new = []
        for k in range(a, end):
            if not own[k - a] and not m[k - s.lo[b]]: m[k - s.lo[b]] = 1; new.append(k)
        if b == ".bss" or a in s.strings: return
        for k in new:
            if k % 4 == 0 and all(k + i - s.lo[b] < len(m) and m[k + i - s.lo[b]] for i in range(4)): s.word(k, b)
    def start(s, v):
        """what begins at an address: function, object, string or nothing"""
        x = s.img.section(v)
        if not x: return None
        if x[0] not in (".data", ".rdata"): return "function" if v in s.g.functions or v in s.g.defs else None
        if v in s.g.known: return "object"
        if v < s.hi[".data"] or x[0] == ".rdata":
            if x[0] == ".rdata" and text_at(s.img, v) > 1 and (v == s.lo[".rdata"] or s.img.read(v - 1, 1) == b"\0"): return "string"
        return None
    def value(s, a): return struct.unpack("<I", s.img.read(a, 4))[0]
    def column(s, a, what):
        """the other rows of the table at the same place: how many are not 0, and do all begin something of the same kind"""
        r = s.row.get(a)
        if r: vals = [s.value(x) for x in range(r[0] + (a - r[0]) % r[1], r[2] - 3, r[1])]
        else:
            p = s.g.before(a); q = min(s.g.next(a), s.hi[s.block(a)]); vals = [s.value(x) for x in range(p + (a - p) % 4, q - 3, 4)] if p is not None and q - p < 1 << 20 else []
        vals = [v for v in vals if v]
        if len(vals) >= 4 and len(set(vals)) > 1 and all(s.start(v) == what for v in vals): return True
        p = s.g.before(a); q = min(s.g.next(a), s.hi[s.block(a)])                     # no table by its type: rows side by side at one distance
        for step in range(4, 132, 4):
            run = []
            for way in (-step, step):
                x = a if way > 0 else a - step
                while p is not None and p <= x < q - 3 and s.start(s.value(x)) == what: run.append(s.value(x)); x += way
            if len(set(run)) >= 4: return True
        return False
    def proven(s, a):
        """config/data_pointers.csv: places read one by one"""
        return any(r["what"] == "pointer" and s.hit(r, a) for r in s.proofs)
    def hit(s, r, a):
        at, step, rows = int(r["offset"], 16), int(r["step"]), int(r["rows"])
        if r["object"] in s.byrecord:
            q = s.row.get(a)
            if not q or not re.match(r["object"] + r"\b", s.g.paint[q[0]][3].replace("struct ", "")) or (a - q[0]) % step != at: return False
        else:
            o = a - C.lookup(s.g.addr, r["object"]) - at
            if o < 0 or o % step or o // step >= rows: return False
        if not r["when"]: return True
        o, v = r["when"].split("="); return s.value(a - at + int(o, 16)) == int(v)
    def place(s, v):
        """a place of data, on a multiple of 4, whatever stands there"""
        return v % 4 == 0 and s.block(v) is not None
    def places(s, a, k):
        """no start is known, but every value of the table's column that is not 0 (4 rows or more) is a place of data; for unknown types 4 different ones side by side at one distance"""
        r = s.row.get(a); p = s.g.before(a); three = lambda v: all(32 <= x < 127 for x in struct.pack("<I", v)[:3])      # three letters and a 0 look like an address
        if r: vals = [s.value(x) for x in range(r[0] + (a - r[0]) % r[1], r[2] - 3, r[1])]
        elif k == "n" and p is not None and p in s.g.paint and a < p + len(s.g.paint[p][0]): vals = [s.value(x) for x in range(p, p + len(s.g.paint[p][0]) - 3, 4)]
        else: vals = []
        vals = [v for v in vals if v]
        if len(vals) >= 4 and len(set(vals)) > 1 and all(map(s.place, vals)) and not all(map(three, vals)): return True
        if k not in "?u" or p is None: return False
        q = min(s.g.next(a), s.hi[s.block(a)])
        for step in range(4, 36, 4):
            run = []
            for way in (-step, step):
                x = a if way > 0 else a - step
                while p <= x < q - 3 and s.place(s.value(x)): run.append(s.value(x)); x += way
            if len(set(run)) >= 4 and not all(map(three, run)): return True
        return False
    def pointer(s, a, v, grade):
        t = s.target(v)
        if t: s.rel[a] = t; s.words.append((a, "pointer " + grade, t[2], t[0]))
        return bool(t)
    def kind(s, a, b): k = s.cls[b][a - s.lo[b]:a - s.lo[b] + 4]; return chr(k[0]) if len(set(k)) == 1 else "h" if set(k) <= set(b"ch") else "u"
    def word(s, a, b):
        """a word that is not 0: a pointer, if there is evidence for it; all others are told by numbers() when every place is known"""
        v = s.value(a); k = s.kind(a, b)
        if not v or not s.img.section(v): return
        if k == "p" and s.pointer(a, v, "A"): return
        if s.proven(a) and s.pointer(a, v, "C"): return
        if k in "fch": return
        what = s.start(v)
        if what and s.column(a, what) and s.pointer(a, v, "B"): return
        if s.places(a, k): s.pointer(a, v, "D")
    def numbers(s):
        """every other written word whose value lies in the program, and typed pointers that do not: why it is a number, or undecided"""
        text = {x for a, n in s.strings.items() for x in range(a & ~3, a + n, 4)}
        for b in (".data", ".rdata"):
            m = s.has[b]
            for i in range(0, len(m) - 3, 4):
                a = s.lo[b] + i
                if a in s.rel or not all(m[i:i + 4]): continue
                v = s.value(a); x = s.img.section(v); k = s.kind(a, b)
                if not v or not x and k != "p": continue
                s.words.append((a, *s.number(a, v, x, k, a in text), x[0] if x else ""))
    def number(s, a, v, x, k, text):
        if text: return "number", "part of a text"
        n = s.told(a)
        if n: return "number", "by hand: " + n
        if not x: return "number", "pointer type, but no address of the program: a mark"
        if k == "f": return "number", "float by its type"
        if k == "h": return "number", "two short numbers by their type"
        what = s.start(v); r = s.row.get(a); p = s.g.before(a); w = s.g.paint.get(p) if p is not None else None; vals = []
        if r: vals = [s.value(y) for y in range(r[0] + (a - r[0]) % r[1], r[2] - 3, r[1])]
        elif w and k == "n" and a < p + len(w[0]): vals = [s.value(y) for y in range(p, p + len(w[0]) - 3, 4)]
        odd = sum(1 for y in vals if y and not s.start(y) and not s.place(y))
        if k in "ncu" and odd and not what and not s.place(v): return "number", f"{'number' if k == 'n' else 'bytes' if k == 'c' else 'open'} by its type, and {odd} values of the same column are no place anything could start at"
        if x[0] not in (".data", ".rdata"): return ("undecided", f"equals the start of a {what}") if what else ("number", "would lead into the middle of code")
        if v % 4 and what != "string": return "number", "no multiple of 4, nothing begins there"
        c = struct.pack("<I", v)
        if k == "c" and not what and all(32 <= y < 127 for y in c[:3]): return "number", "letters by its type"
        return "undecided", "equals the start of a " + what if what else "a place of data"
    def told(s, a): return next((r["evidence"] for r in s.proofs if r["what"] == "number" and s.hit(r, a)), None)
    def target(s, v):
        """(symbol, distance, kind) for an address, and the place is taken along"""
        b = s.block(v); g = s.g
        if not b:
            d = g.defs.get(v)
            if d: return d[0], 0, "static function" if d[2] else "function"
            if g.names.get(v): return g.names[v][0], 0, "library function" if v in g.lib else "function without a source"
            if v in g.lib: return g.lib[v], 0, "library function"
            if v in g.functions: s.outside[v] = 1; return f"_sub_{v:X}", 0, "function without a source"
            return None
        p = g.before(v)
        if p is not None and p in g.defs and v >= p + g.defs[p][1] and s.start(v) != "string":      # behind an object of src: a place of its own; a text ends by itself (below)
            g.known.add(v); bisect.insort(g.starts, v); s.add(v); return f"data_{v:X}", 0, "object"
        if p in g.lib: return g.lib[p], v - p, "library object"
        if p is not None and p in g.defs and (v < p + g.defs[p][1]): return g.defs[p][0], v - p, "static object of src" if g.defs[p][2] else "object of src"
        if v not in g.known and b == ".rdata":
            n = text_at(s.img, v)
            if n == 1 and v % 4 == 0 and s.start(s.value(v)) == "function": n = 0         # no empty text but a table: its first function starts at a multiple of 256 (0x477664)
            if n and not (p in g.size and v < p + g.size[p]): s.strings.setdefault(v, n); s.add(v); return f"text_{v:X}", 0, "string"
        if v not in g.known and (p is None or s.block(p) != b or v >= p + g.size.get(p, 0)):      # nothing known holds it: a place of its own
            g.known.add(v); bisect.insort(g.starts, v); bisect.insort(g.ends, v); p = v
        s.add(p)
        if v in g.known or g.names.get(p): return (g.names[p] or [f"data_{p:X}"])[0], v - p, "object"
        return f"data_{p:X}", v - p, "object"

    def symbols(s):
        """{name: (block, offset, external)} of all that is defined here"""
        out = {}
        for a in s.seen:
            b = s.block(a)
            if a in s.g.defs: continue
            if a in s.strings and a not in s.g.known: out[f"text_{a:X}"] = (b, s.packed(b, a - s.lo[b]), False); continue
            for n in s.g.names.get(a) or [f"data_{a:X}"]: out[n] = (b, s.packed(b, a - s.lo[b]), n in s.g.want or not n.startswith("data_"))
        return out
    def contents(s, b):
        m = s.has[b]; raw = bytearray(s.img.read(s.lo[b], len(m)))
        for i, k in enumerate(m):
            if not k: raw[i] = 0
        for a, (n, d, _) in s.rel.items():
            if s.block(a) == b: struct.pack_into("<I", raw, a - s.lo[b], d)
        return raw
    def write(s, path):
        syms = s.symbols(); names = {}; table = bytearray(); strs = bytearray(4); count = 0
        def sym(name, value, section, cls):
            nonlocal count
            e = name.encode()
            if len(e) > 8: f = struct.pack("<II", 0, len(strs)); strs.extend(e + b"\0")
            else: f = e.ljust(8, b"\0")
            table.extend(struct.pack("<8sIhHBB", f, value, section, 0, cls, 0)); names[name] = count; count += 1
        for n, (b, o, ext) in sorted(syms.items()): sym(n, o, BLOCKS.index(b) + 1, 2 if ext else 3)
        for n in sorted({t[0] for t in s.rel.values()} - set(syms)): sym(n, 0, 0, 2)
        body = bytearray(); heads = []; at = 20 + 40 * 3
        for b, flag in zip(BLOCKS, (0xC0500040, 0xC0500080, 0x40500040)):
            n = s.bss if b == ".bss" else s.hi[b] - s.lo[b]
            if b == ".bss": heads.append(struct.pack("<8s6IHHI", b.encode(), 0, 0, n, 0, 0, 0, 0, 0, flag)); continue
            r = [(a - s.lo[b], names[t[0]]) for a, t in sorted(s.rel.items()) if s.block(a) == b]; raw = at + len(body); body += s.contents(b); body += bytes(-len(body) % 4); rp = at + len(body); many = len(r) > 65534
            if many: r.insert(0, (len(r) + 1, 0))
            for o, i in r: body += struct.pack("<IIH", o, i, 6 if (o, i) != r[0] or not many else 0)
            heads.append(struct.pack("<8s6IHHI", b.encode(), 0, 0, n, raw, rp, 0, min(len(r), 65535), 0, flag | (0x1000000 if many else 0)))
        struct.pack_into("<I", strs, 0, len(strs))
        with open(path, "wb") as f: f.write(struct.pack("<HHIIIHH", 0x14C, 3, 0, at + len(body), count, 0, 0) + b"".join(heads) + body + table + strs)

def verify(path, data):
    """lay the object out at the original addresses and compare: [(address, what)] of all that differs. Reads the written file, not what is in memory"""
    img, g = data.img, data.g; b = open(path, "rb").read(); secs, sy = coff(path); bad = []; place = {}
    zero = {data.packed(".bss", a - data.lo[".bss"]): a for a in data.seen if data.block(a) == ".bss" and a not in g.defs}
    for i, (n, v, sc, t, c) in sy.items():
        if sc > 0: place[i] = data.lo[BLOCKS[sc - 1]] + v if BLOCKS[sc - 1] != ".bss" else zero.get(v, 0)
    byname = {}
    for a, d in g.defs.items(): byname.setdefault(d[0], a)
    for a, n in g.lib.items(): byname.setdefault(n, a)
    for i, (n, v, sc, t, c) in sy.items():
        want = byname.get(n); want = C.lookup(g.addr, n.lstrip("_")) if want is None else want
        if sc == 0: place[i] = want
        elif n.startswith(("text_", "data_")): want = int(n[5:], 16)
        if want is not None and place[i] != want: bad.append((place[i], f"{n} stands at another place"))
    for k, name in enumerate(BLOCKS):
        if name == ".bss":
            if any(img.read(data.lo[name], data.hi[name] - data.lo[name])): bad.append((data.lo[name], "zero part is not zero"))
            continue
        h = secs[k]; raw = bytearray(b[h[4]:h[4] + h[3]]); n = h[7]; first = 0
        if h[9] & 0x1000000: n = struct.unpack_from("<I", b, h[5])[0]; first = 1
        for r in range(first, n):
            o, i, t = struct.unpack_from("<IIH", b, h[5] + r * 10)
            if t != 6 or place.get(i) is None: bad.append((data.lo[name] + o, "relocation to an unknown place")); continue
            struct.pack_into("<I", raw, o, (struct.unpack_from("<I", raw, o)[0] + place[i]) & 0xFFFFFFFF)
        orig = img.read(data.lo[name], len(raw)); has = data.has[name]
        bad += [(data.lo[name] + i, "byte differs") for i in range(len(raw)) if raw[i] != (orig[i] if has[i] else 0)]
    return bad

def unlinked(d):
    """places whose value lies in the program and that are neither a relocation nor told as a number with its reason: [(address, why)]. Asks the contents again, whatever the decisions were"""
    told = {a: x for a, x, _, _ in d.words}; out = []
    for b in (".data", ".rdata"):
        for i in range(0, len(d.has[b]) - 3, 4):
            a = d.lo[b] + i
            if a not in d.rel and all(d.has[b][i:i + 4]) and d.value(a) and d.img.section(d.value(a)) and told.get(a) != "number": out.append((a, told.get(a, "in no list")))
    return out

def main():
    out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else j("build", "link")
    if not C.below_build(out): print("NOT PROCESSED: --out has to lie below build/: what is written there holds values of the original"); return 2      # 330
    os.makedirs(out, exist_ok=True); img = Image(); g = Game(img); d = Data(img, g); path = os.path.join(out, "gamedata.obj"); d.write(path)
    with open(os.path.join(out, "words.csv"), "w", newline="") as f:
        w = csv.writer(f); w.writerow(["address", "object", "type", "decision", "why", "to"])
        for a, x, y, z in sorted(d.words):
            p = g.before(a); q = g.paint.get(p) if p is not None else None; w.writerow([hex(a), (g.names.get(p) or [hex(p or 0)])[0] + f"+{a - (p or 0):#x}", q[3] if q else "", x, y, z])
    syms = d.symbols(); needs = collections.defaultdict(set)
    for t in d.rel.values():
        if t[0] not in syms: needs[t[0]].add(t[2])
    with open(os.path.join(out, "needs.csv"), "w", newline="") as f:
        w = csv.writer(f); w.writerow(["symbol", "kind"]); w.writerows((n, " ".join(sorted(k))) for n, k in sorted(needs.items()))
    for b in BLOCKS: print(f"{b}: block {d.hi[b] - d.lo[b]}, written {sum(d.has[b])}" + ("" if b == ".bss" else f", not 0 {sum(1 for x, k in zip(img.read(d.lo[b], len(d.has[b])), d.has[b]) if x and k)}"))
    print("symbols", len(syms), "words", sorted(collections.Counter(x[1] + ("" if x[1] == "number" else ": " + x[2]) for x in d.words).items())); print("names asked for", collections.Counter(" ".join(sorted(k)) for k in needs.values()))
    left = unlinked(d); print("neither a pointer nor a number with its reason:", len(left), left[:3]); bad = verify(path, d); print("laid out at the original addresses:", "equal" if not bad else f"{len(bad)} differences, first {bad[0][0]:#x} {bad[0][1]}"); return bool(bad or left)

if __name__ == "__main__": sys.exit(main())
