"""Compare the FINISHED program (default.xbe with the linker's game.map and game.exe) with the retail file, place by place. Exit code 1 on any FAULT, 2 when it could not be done.
What is only counted leaves the exit code 0: differences in the SDK's libraries (other versions), in functions we do not call matching, and the lists "doubtful". They are printed and have to be read.

usage: python tools/linkaudit.py DIR [--retail FILE] [--list FILE] [--undecided FILE] [--all]      DIR: where tools/link.py wrote; --list: every finding as csv

It shares NOTHING with the maker of the data (tools/gendata.py, tools/link.py, config/data_pointers.csv, words.csv are not read, no declared type is asked for).
From our side: the image, the map, the relocation table of game.exe (which words of ours are addresses) and the symbols of the objects (statics are not in the map).
DIR/fesl.csv, if link.py --fesl-mixed wrote one, only takes an excuse away: what it says comes from src/fesl is judged like the game, not passed over as a stand-in.
What it cannot decide counts as an incomplete check, by retail place, kind and, where ours names something else, what ours names. config/linkaudit_known.csv lists these PLACES, each with its number: a row without an address gives the reason of its kind,
a row with an address the place, with a reason of its own where that of the kind does not say enough. A place that is not listed, or has more than its number, counts and is printed. A place without any reason explains nothing.
A listed kind is no evidence that anything is right. --undecided FILE writes all places. What rests on our declaration only is told in the shares and is not "undecided".
Names with addresses (config/symbols*, sub_XXXXX) are our claim: a hypothesis, tested by every reference. What is expected comes from the retail image:

pair       a retail place T and our place V that the same operand of the same instruction names. Functions are paired by name and by the calls of paired functions, then walked
evidence   what the retail code does with a value: read or written through it, called, multiplied (then it is a number), handed to a function that does one of these
extent     bytes that retail treats as one object: a base with its largest offset, a length that a filling or copying function gets, rep movs / stos, an index or a pointer with its last value
border     two neighbouring retail places that do not keep their distance in ours. A border inside an extent is a fault
"""
import bisect, collections, csv, difflib, os, re, struct, sys
import capstone
from capstone import x86 as X
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); j = lambda *a: os.path.join(ROOT, *a)
AUTO = re.compile(r"(?:sub|dword|word|byte|flt|dbl|off|unk|data|text)_([0-9A-Fa-f]{5,6})$")
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True
BIG = 1 << 40

def undone(why): import verdict; print("INCOMPLETE:", why); sys.exit(verdict.close(0, 1))      # not the 1 of a fault
class Image:
    def __init__(s, path):
        s.d = d = open(path, "rb").read(); u = lambda o: struct.unpack_from("<I", d, o)[0]; s.base = b = u(0x104); s.sections = []
        for i in range(u(0x11C)): f, va, vs, raw, rs, nm = struct.unpack_from("<6I", d, u(0x120) - b + i * 56); s.sections.append((d[nm - b:d.index(b"\0", nm - b)].decode(), va, vs, raw, rs, f))
        s.by = sorted(s.sections, key=lambda x: x[1]); s.at = [x[1] for x in s.by]
    def section(s, a): k = bisect.bisect_right(s.at, a) - 1; return s.by[k] if k >= 0 and a < s.by[k][1] + s.by[k][2] else None
    def name(s, a): x = s.section(a); return x[0] if x else ""
    def read(s, a, n):
        x = s.section(a)
        if not x: return b""
        n = min(n, x[1] + x[2] - a); o = a - x[1]; b = s.d[x[3] + o:x[3] + min(o + n, x[4])] if o < x[4] else b""; return b + bytes(n - len(b))
    def u32(s, a): b = s.read(a, 4); return struct.unpack("<I", b)[0] if len(b) == 4 else None

def coff(path):
    b = open(path, "rb").read(); _, ns, _, sp, n, opt, _ = struct.unpack_from("<HHIIIHH", b); strs = sp + n * 18; sy = {}; i = 0
    secs = [struct.unpack_from("<8s6IHHI", b, 20 + opt + k * 40) for k in range(ns)]
    while i < n:
        m, v, sc, t, c, aux = struct.unpack_from("<8sIhHBB", b, sp + i * 18)
        if m[:4] == b"\0" * 4: o = strs + struct.unpack("<I", m[4:])[0]; m = b[o:b.index(b"\0", o)]
        sy[i] = (m.rstrip(b"\0").decode("latin1"), v, sc, t, c); i += 1 + aux
    rel = [[struct.unpack_from("<IIH", b, h[5] + r * 10) for r in range(h[7])] if not h[9] & 0x1000000 else [] for h in secs]
    return secs, sy, rel, b

def names():
    """our claim: {name: retail address}"""
    out = {}; d = j("config", "symbols")
    for p in [j("config", "symbols.txt")] + [os.path.join(d, f) for f in sorted(os.listdir(d))]:
        for l in open(p):
            q = l.split("#")[0].split()
            if len(q) == 2: out.setdefault(q[1], int(q[0], 16))
    return out

class Ours:
    """the finished program: symbols by place, and which words are addresses"""
    def __init__(s, folder, claim):
        s.img = Image(os.path.join(folder, "default.xbe")); e = open(os.path.join(folder, "game.exe"), "rb").read(); pe = struct.unpack_from("<I", e, 60)[0]; n, opt = struct.unpack_from("<H", e, pe + 6)[0], struct.unpack_from("<H", e, pe + 20)[0]
        secs = [struct.unpack_from("<8s6I", e, pe + 24 + opt + k * 40) for k in range(n)]; text = next(x for x in secs if x[0].startswith(b".text")); base = struct.unpack_from("<I", e, pe + 52)[0]
        s.move = s.img.sections[0][1] - text[2]; s.rel = set(); s.sym = collections.defaultdict(list); s.obj = {}; s.missing = []
        for x in secs:                                                               # the image builder moves all sections by one distance: checked, not believed
            m = next((y for y in s.img.sections if y[0] == x[0].rstrip(b"\0").decode()), None)
            if m and m[1] != x[2] + s.move: undone("sections moved by different distances")
        r = next(x for x in secs if x[0].startswith(b".reloc")); o, end = r[4], r[4] + r[1]
        while o < end - 7:
            page, size = struct.unpack_from("<II", e, o)
            if not size: break
            for w, in struct.iter_unpack("<H", e[o + 8:o + size]):
                if w >> 12 == 3: s.rel.add(page + (w & 4095) + s.move)
            o += size
        for l in open(os.path.join(folder, "game.map"), errors="replace"):
            m = re.match(r"\s+[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) (.{0,5}?) *(\S+)\s*$", l)
            if m: v = int(m[2], 16) - base + s.move; s.sym[v].append(m[1]); s.obj[m[4], m[1]] = v
        s.claim = claim; s.statics(folder)
        s.named = {}                                                                 # {our place: retail place} by name; a place may have several names (folded functions)
        for v, ns in s.sym.items():
            t = {x for x in map(s.retail, ns) if x is not None}
            if t: s.named[v] = t
        for k, vs in s.filed.items():                                                # "FILE:NAME": one place, or none at all
            if len(vs) > 1: s.twofold.append(k)
            else: s.named.setdefault(min(vs), set()).add(claim[k])
        s.places = sorted(s.sym); s.lib = {v for (f, n), v in s.obj.items() if ":" in f or f.startswith("<")} - {v for (f, n), v in s.obj.items() if ":" not in f and not f.startswith("<")}
        s.functions = [p for p in s.places if (s.img.section(p) or [0] * 6)[5] & 4]
    def retail(s, n):
        n = n.lstrip("_")
        if n.startswith("$"): return None                                            # made by the compiler, the same name in every object
        if n in s.claim: return s.claim[n]
        m = AUTO.match(n) or AUTO.match(n.split("$S")[0]); return int(m[1], 16) if m else None
    def statics(s, folder):
        """a section of an object lies where one of its public symbols, or an address in a function that is placed, says; then its statics have a place too. The object says itself from which source it was made: rows "FILE:NAME" hold for that one"""
        s.filed = collections.defaultdict(set); s.twofold = []
        paths = [l.strip().strip('"') for l in open(os.path.join(folder, "link.rsp")) if l.strip().endswith('.obj"')]
        for p in paths:
            b = re.split(r"[\\/]", p)[-1]; q = next((x for x in (os.path.join(folder, b), p) if os.path.exists(x)), None)
            if not q: s.missing.append(b); continue
            secs, sy, rel, raw = coff(q); at = {}; todo = []; k = raw.find(b".file\0\0\0"); f = raw[k + 18:].split(b"\0")[0].decode("latin1").replace("\\", "/") if k >= 0 else ""; f = "src/" + f.rsplit("/src/", 1)[1] if "/src/" in f else ""
            for i, (n, v, sc, t, c) in sy.items():
                if sc > 0 and c in (2, 3) and (b, n) in s.obj and (c == 2 or t == 32): at.setdefault(sc, collections.Counter())[s.obj[b, n] - v] += 1
            at = {k: c.most_common(1)[0][0] for k, c in at.items() if len(c) == 1}; todo = list(at)
            while todo:
                k = todo.pop(); h = secs[k - 1]
                for o, i, t in rel[k - 1]:
                    n, v, sc, _, c = sy[i]
                    if t != 6 or sc <= 0 or sc in at: continue
                    x = s.img.u32(at[k] + o)
                    if x is not None and h[4]: at[sc] = (x - v - struct.unpack_from("<I", raw, h[4] + o)[0]) & 0xFFFFFFFF; todo.append(sc)      # the distance may be negative: without the mask six tables of tagfield.c had no place
            for n, v, sc, t, c in sy.values():
                if sc in at and c == 3 and not n.startswith((".", "$")):
                    if n not in s.sym[at[sc] + v]: s.sym[at[sc] + v].append(n)
                    w = f"{f}:{re.sub(r'[$]S[0-9]+$', '', n[1:] if n.startswith('_') else n)}"
                    if f and w in s.claim and ":$" not in w: s.filed[w].add(at[sc] + v)      # start functions ($E1 ..) not: they are paired by their turn, never by our name
        s.sym = {k: v for k, v in s.sym.items() if v}

ENTRY, KERNEL = 0xA8FC57AB, 0x5B6D40B6                                               # with these the header of a finished program hides its entry and its list of kernel functions
def iter_words(i, a):
    while i.u32(a): yield i.u32(a); a += 4

def fields(i):
    """the operands of 4 bytes of an instruction: (offset in it, kind, value); kinds: rel, abs, idx, imm"""
    out = []
    if i.imm_size == 4 and i.imm_offset:
        op = [x for x in i.operands if x.type == X.X86_OP_IMM]
        out.append((i.imm_offset, "rel" if i.group(X.X86_GRP_JUMP) or i.group(X.X86_GRP_CALL) else "imm", op[-1].imm & 0xFFFFFFFF if op else 0))
    elif (i.group(X.X86_GRP_JUMP) or i.group(X.X86_GRP_CALL)) and i.operands and i.operands[0].type == X.X86_OP_IMM and i.size >= 5: out.append((i.size - 4, "rel", i.operands[0].imm & 0xFFFFFFFF))
    m = next((x.mem for x in i.operands if x.type == X.X86_OP_MEM), None)
    if m and i.disp_size == 4 and i.disp_offset: out.append((i.disp_offset, "idx" if m.base or m.index else "abs", m.disp & 0xFFFFFFFF))
    return tuple(out)

GONE = object()
class Use:
    """what one retail function does with its arguments, its this and the constants in it. A walk along the instructions; at a label only what both ways agree on stays"""
    def __init__(s, r, f): s.r = r; s.args = collections.defaultdict(set); s.sites = collections.defaultdict(set); s.calls = []; s.extents = []; s.fills = False; s.walk(f)
    def mark(s, o, what):
        if o is None or o[0][0] == "place": return
        k, off = o
        if what[0] == "least": what = "least", (what[1][0] + (off or 0), *what[1][1:]); (s.args[k[1]] if k[0] == "arg" else s.sites[k]).add(what); return
        if k[0] == "arg": s.args[k[1]].add((what[0], (what[1] + off) if what[0] == "read" and off is not None else 0 if what[0] == "read" else what[1]))
        else: s.sites[k].add((what[0], (what[1] + (off or 0)) if what[0] == "read" else what[1]))
    def walk(s, f):
        r = s.r; regs = {}; slots = {}; depth = 0; wait = {}; idx = {}; steps = {}; live = True; frame = None; lost = False; asked = bound = None      # bound: (argument, M, its slot) in the straight line behind "cmp [argument], M / jb"
        goals = {i.operands[0].imm for i in r.code(f) if i.group(X.X86_GRP_JUMP) and i.operands and i.operands[0].type == X.X86_OP_IMM} | {r.u32(q) for x, e, _ in r.tables.get(f, ()) for q in range(x, e, 4)}
        for i in r.code(f):
            a = i.address
            if a in goals: asked = bound = None
            if a in wait:
                w = wait.pop(a)
                if not live: regs, slots, depth = dict(w[0]), dict(w[1]), w[2]; live = True
                else: regs = {k: v for k, v in regs.items() if w[0].get(k) == v}; slots = {k: v for k, v in slots.items() if w[1].get(k) == v}
                idx = {}
            elif not live:
                if i.mnemonic in ("nop", "int3") or i.op_str in ("esp, [esp]", "edi, edi", "ecx, [ecx]", "ebx, [ebx]", "edi, [edi]", "esi, [esi]"): continue      # padding
                regs = {}; slots = {}; idx = {}; live = True
            m = i.mnemonic; ops = i.operands; reg = lambda n: i.reg_name(ops[n].reg) if len(ops) > n and ops[n].type == X.X86_OP_REG else None; imm = lambda n: ops[n].imm & 0xFFFFFFFF if len(ops) > n and ops[n].type == X.X86_OP_IMM else None
            mem = next((x for x in ops if x.type == X.X86_OP_MEM), None); slot = None
            if mem:
                b, x = i.reg_name(mem.mem.base) if mem.mem.base else None, i.reg_name(mem.mem.index) if mem.mem.index else None; d = mem.mem.disp
                if b == "esp" and not x: slot = d - depth
                elif b == "ebp" and frame is not None and not x: slot = d - frame
                elif m != "lea":
                    if b in regs and (not x or mem.mem.scale > 1):
                        s.mark(regs[b], ("read", d + mem.size if not x else 0))
                        if not x and regs[b][1] is not None and regs[b][1] + d < 0: s.mark(regs[b], ("below", 0))
                    if x and mem.mem.scale > 1 and x in regs: s.mark(regs[x], ("index", mem.mem.scale))
                    T = d & 0xFFFFFFFF
                    if (b or x) and r.data(T): idx[x or b] = (T, mem.mem.scale if x else 1, mem.size)
            if bound and slot == bound[2] and ops and ops[0].type == X.X86_OP_MEM and m not in ("cmp", "test", "push"): bound = None
            if m == "cmp" and slot is not None and slot > 0 and slot % 4 == 0 and slot not in slots and not lost and ops[0].type == X.X86_OP_MEM and ops[0].size == 4 and imm(1): asked = slot // 4 - 1, imm(1), slot; bound = None
            elif i.group(X.X86_GRP_JUMP) or m in ("call", "ret"): bound = asked if m == "jb" else None; asked = None
            else: asked = None
            value = lambda n: regs.get(reg(n)) if reg(n) else (("const", a, imm(n)), 0) if imm(n) is not None else slots.get(slot) if slot is not None and ops[n].type == X.X86_OP_MEM else (("place", mem.mem.disp & 0xFFFFFFFF), 0) if mem and ops[n].type == X.X86_OP_MEM and not mem.mem.base and not mem.mem.index and ops[n].size == 4 else None
            if m == "push": depth += 4; v = value(0); slots.pop(-depth, None); v and slots.__setitem__(-depth, v)
            elif m == "pop":
                v = slots.get(-depth); depth -= 4
                if reg(0): regs.pop(reg(0), None); v and regs.__setitem__(reg(0), v)
            elif m == "call":
                g = imm(0); n = r.cleans(g) if g is not None else None; given = {}
                if g is None:
                    if reg(0) in regs: s.mark(regs[reg(0)], ("called", 0))
                    if slot is not None and slot in slots: s.mark(slots[slot], ("called", 0))
                for k in range(12):
                    v = slots.get(-depth + 4 * k)
                    if v: given[k] = v
                if "ecx" in regs: given["ecx"] = regs["ecx"]
                if "edx" in regs: given["edx"] = regs["edx"]
                if g is not None:
                    told = tuple(sorted((k, v[0][2]) for k, v in given.items() if isinstance(k, int) and v[0][0] == "const" and v[1] == 0))
                    for k, v in given.items(): s.mark(v, ("pass", (g, k, v[1], told)))
                    s.calls.append((a, g, given))
                for x in ("eax", "ecx", "edx"): regs.pop(x, None); idx.pop(x, None)
                depth -= n or 0
                if n is None: slots = {}; lost = True                                # called through a pointer: how much it takes from the stack is not known
            elif m.startswith("rep") and ("movs" in m or "stos" in m):
                s.fills = True; w = 4 if m.endswith("d") else 2 if m.endswith("w") else 1; c = regs.get("ecx")
                for x in ("edi",) + (("esi",) if "movs" in m else ()):
                    if x in regs:
                        s.mark(regs[x], ("read", 0))
                        if c and c[0][0] == "const" and c[1] is not None: s.mark(regs[x], ("least", ((c[0][2] + c[1]) * w, bound[0], bound[1])) if bound else ("read", (c[0][2] + c[1]) * w))
                        if c and c[0][0] == "arg": s.mark(regs[x], ("sized", c[0][1]))
                        if c and c[0][0] == "place" == regs[x][0][0]: r.ranges.add((regs[x][0][1], c[0][1]))      # a start and a length kept at two places
                for x in ("ecx", "edi", "esi"): regs.pop(x, None)
            elif m == "ret" or m == "jmp":
                if m == "jmp" and imm(0) is not None:
                    if imm(0) > a: wait.setdefault(imm(0), (dict(regs), dict(slots), depth))
                    if not r.inside(f, imm(0)):
                        for k in range(12):
                            if slots.get(-depth + 4 * k + 4): s.mark(slots[-depth + 4 * k + 4], ("pass", (imm(0), k, slots[-depth + 4 * k + 4][1])))
                        if "ecx" in regs: s.mark(regs["ecx"], ("pass", (imm(0), "ecx", regs["ecx"][1])))
                elif m == "jmp" and reg(0) in regs: s.mark(regs[reg(0)], ("called", 0))
                live = False
            elif i.group(X.X86_GRP_JUMP):
                if imm(0) is not None and imm(0) > a and imm(0) not in wait: wait[imm(0)] = (dict(regs), dict(slots), depth)
            elif m == "mov" and reg(0) == "ebp" and reg(1) == "esp": frame = depth; regs.pop("ebp", None)
            elif m == "mov" and reg(0) and ops[0].size == 4:
                v = value(1); regs.pop(reg(0), None); idx.pop(reg(0), None)
                if v: regs[reg(0)] = v
                elif not lost and slot is not None and slot > 0 and slot % 4 == 0 and slot not in slots: regs[reg(0)] = (("arg", slot // 4 - 1), 0)
            elif m == "mov" and slot is not None and ops[0].type == X.X86_OP_MEM: slots[slot] = value(1)
            elif m == "mov":
                v = value(1)
                if v and ops[0].type == X.X86_OP_MEM and ops[0].size == 4: s.mark(v, ("kept", mem.mem.disp if mem and not mem.mem.base and not mem.mem.index else -1))
            elif m == "lea" and reg(0):
                v = regs.get(b) if b else None; x_ = x; regs.pop(reg(0), None); idx.pop(reg(0), None)
                if slot is not None: pass
                elif v: regs[reg(0)] = (v[0], None if x_ or v[1] is None else v[1] + d)
                elif r.data(d & 0xFFFFFFFF): regs[reg(0)] = (("const", a, d & 0xFFFFFFFF), None if b or x_ else 0)
            elif m in ("add", "sub") and reg(0):
                if reg(0) == "esp": depth += (imm(1) or 0) * (1 if m == "sub" else -1)
                else:
                    v = regs.get(reg(0)); n = ops[1].imm if ops[1].type == X.X86_OP_IMM else None; w = value(1) if n is None else (("const", a, n & 0xFFFFFFFF), 0)
                    if n is not None and m == "add": steps[reg(0)] = n
                    if m == "sub" and n is None and v: v[0][0] == "const" and r.data(v[0][2]) and s.mark(v, ("read", 0)); regs.pop(reg(0), None)
                    elif m == "sub" and w and r.data(w[0][2] if w[0][0] == "const" else 0): s.mark(w, ("read", 0)); regs.pop(reg(0), None)      # the distance from a place
                    elif not v and w and n is not None and r.data(w[0][2]): regs[reg(0)] = (w[0], None)
                    elif v: regs[reg(0)] = (v[0], None if n is None or v[1] is None else v[1] if m == "add" else v[1] - n)      # "add" is the step of a loop: the walk stays at the first round
                    elif w and n is None and m == "add": regs[reg(0)] = (w[0], None)
            elif m in ("inc", "dec"): reg(0) and steps.__setitem__(reg(0), 1)
            elif m == "cmp":
                v = value(0); n = imm(1)
                if n is not None and reg(0):
                    if v and v[0][0] == "const" and r.data(v[0][2]) and r.data(n) and v[0][2] < n < v[0][2] + (1 << 20): s.extents.append((v[0][2], n - steps.get(reg(0), n - v[0][2]) + 1, a, "a pointer runs over it in steps")); s.sites["const", a, n].add(("end", v[0][2]))
                    if reg(0) in idx and 1 < n < 1 << 20 and s.back(r, i): T, sc, w = idx[reg(0)]; s.extents.append((T, T + (n - steps.get(reg(0), n)) * sc + w, a, "an index runs over it"))
                if v and v[0][0] == "arg" and n is not None: s.mark(v, ("cmp", n))
            elif m in ("imul", "mul", "shl", "shr", "sar", "div", "idiv", "and", "or", "neg", "not", "xor", "sbb"):
                for n in range(len(ops)):
                    v = value(n)
                    if v and not (m == "xor" and reg(0) == reg(1)) and m not in ("and", "or", "neg", "not", "xor", "sbb"): s.mark(v, ("arith", m))      # "and" also chooses between an address and 0: it proves nothing
                if m == "shr" and reg(0) in regs and regs[reg(0)][0][0] in ("arg", "place"): regs[reg(0)] = (regs[reg(0)][0], None)       # a length in units of 4
                elif reg(0): regs.pop(reg(0), None); idx.pop(reg(0), None)
                if m in ("mul", "div", "idiv") or m == "imul" and len(ops) == 1: regs.pop("eax", None); regs.pop("edx", None)
            elif m.startswith(("cvtsi2ss", "fild")): v = value(len(ops) - 1); v and s.mark(v, ("arith", m))
            else:
                try: gone = i.regs_access()[1]
                except capstone.CsError: gone = ()
                for x in gone: x = i.reg_name(x); regs.pop({"al": "eax", "ah": "eax", "ax": "eax", "bl": "ebx", "cl": "ecx", "dl": "edx"}.get(x, x), None); idx.pop(x, None)
    def back(s, r, i):
        """is the comparison followed by a jump back on "less" or "not equal"?"""
        k = r.after(i.address + i.size); return bool(k) and k.mnemonic in ("jl", "jb", "jne", "jle", "jbe") and k.operands[0].imm < i.address and k.mnemonic in ("jl", "jb", "jne")

class Retail(Image):
    def __init__(s, path, starts):
        super().__init__(path); s.size = starts = dict(starts); given = set(starts); text = next(x for x in s.sections if x[0] == ".text"); s.gaps = 0
        ro = next(x for x in s.sections if x[0] == ".rdata"); listed = sorted(starts); own = exceptions(s.read(text[1], text[4]), text[1], s.read(ro[1], ro[4]), ro[1])
        own = {x: n for x, n in own.items() if x not in starts and not (listed and (k := bisect.bisect_right(listed, x) - 1) >= 0 and x < listed[k] + starts[listed[k]])}; starts.update(own); given |= set(own); s.stated = len(own)
        for a, b in zip(sorted(starts), sorted(starts)[1:] + [text[1] + text[4]]):   # code that the listing does not name: from the first byte that is no padding
            e = a + starts[a]
            if not text[1] <= a < text[1] + text[4]: continue
            c = s.read(e, max(min(b, text[1] + text[4]) - e, 0)); k = 0
            while k < len(c) and (c[k] in (0x90, 0xCC, 0) or (e + k) % 16): k += 1
            if k < len(c): starts[e + k] = len(c.rstrip(b"\x90\xCC")) - k; s.gaps += 1
        lo, body = text[1], s.read(text[1], text[4]); goal = set()                   # two functions under one start: split where one ends, on a multiple of 16, and a call or a word of the data leads there
        for m in re.finditer(rb"[\xe8\xe9]", body[:-4]): goal.add(lo + m.start() + 5 + struct.unpack_from("<i", body, m.start() + 1)[0])
        sure = {w for m in re.finditer(rb"[\x68\xb8-\xbf\xe8]", body[:-4]) for w in [struct.unpack_from("<I", body, m.start() + 1)[0] if body[m.start()] != 0xE8 else (lo + m.start() + 5 + struct.unpack_from("<i", body, m.start() + 1)[0]) & 0xFFFFFFFF] if w % 16 == 0 and lo <= w < lo + len(body) and (body[m.start()] != 0xE8 or body[w - lo - 1] in (0xCC, 0xC3))}      # handed on by "push", "mov" or called
        for x in s.sections:
            if x[0] in (".data", ".rdata"): goal |= {w for w, in struct.iter_unpack("<I", s.read(x[1], x[4] & ~3))}
        listed = set(starts); s.splits = 0
        for a in sorted(x for x in starts if lo <= x < lo + len(body)):
            at, end = a, a + starts[a]
            for q in range((a + 16) & ~15, end, 16):
                b = body[max(q - 24, 0) - lo if q - 24 > lo else 0:q - lo].rstrip(b"\x90\xCC")
                w = body[q - lo - 1:q - lo] == b"\xcc" or at <= struct.unpack_from("<I", body, q - lo - 4)[0] < q      # behind a table of jumps there is no "ret"
                if q in sure and (b[-1:] == b"\xc3" or b[-3:-2] == b"\xc2" and b[-1:] == b"\0" or b[-5:-4] == b"\xe9" or b[-2:-1] == b"\xeb" or w or body[q - lo - 1] in (0x90, 0xCC)) or q in goal and w or (b[-1:] == b"\xc3" or b[-3:-2] == b"\xc2" and b[-1:] == b"\0" or b[-5:-4] == b"\xe9" and q in goal) and (q in goal or a not in listed): starts[q] = end - q; starts[at] = q - at; at = q; s.splits += 1
        s.tables = collections.defaultdict(list); at = sorted(starts)                 # a table of jumps on a multiple of 16 is no function: it belongs to the one that jumps through it
        for m in re.finditer(rb"\xff\x24[\x85\x8d\x95\x9d\xad\xb5\xbd]", body[:-7]):
            x = struct.unpack_from("<I", body, m.end())[0]; f = at[max(bisect.bisect_right(at, lo + m.start()) - 1, 0)]
            if x not in starts or x in given or not f < x: continue
            stop = x + starts[x]; end = x
            while end + 4 <= stop and f <= struct.unpack_from("<I", body, end - lo)[0] < x: end += 4
            n = (end - x) // 4; k = end
            if not n: continue
            if struct.pack("<I", end) in body[f - lo:x - lo]:                        # the numbers of the cases, a byte for each value, stand behind it
                while k < stop and body[k - lo] < n: k += 1
            s.tables[f].append((x, end, k)); del starts[x]
            while k < stop and (body[k - lo] in (0x90, 0xCC, 0) or k % 16): k += 1
            if k < stop: starts.setdefault(k, stop - k)
        s.sorted = sorted(starts); s.memo = {}; s.uses = {}; s.clean = {}; s.ranges = set()
        s.lo = {n: (va, va + rs, va + vs) for n, va, vs, raw, rs, f in s.sections}; s.d0, s.d1, s.d2 = s.lo[".data"]; s.r0, s.r1, _ = s.lo[".rdata"]
    def data(s, a): return s.r0 <= a < s.r1 or s.d0 <= a < s.d2
    def owner(s, a): k = bisect.bisect_right(s.sorted, a) - 1; return s.sorted[k] if k >= 0 and a < s.sorted[k] + s.size[s.sorted[k]] else None
    def inside(s, f, a): return f <= a < f + max(s.size.get(f, 0), 1)
    def code(s, f):
        """instructions of a function; a table behind its last jump is no code"""
        if f in s.memo: return s.memo[f]
        n = s.size.get(f); out = []; stop = f + n if n else f + 256; b = s.read(f, stop - f)
        for i in MD.disasm(b, f):
            if i.address >= stop: break
            out.append(i)
            m = next((x.mem for x in i.operands if x.type == X.X86_OP_MEM), None)
            if m and (m.index or m.base) and f < (m.disp & 0xFFFFFFFF) < stop: stop = m.disp & 0xFFFFFFFF      # a jump table or its byte index
            if not n and i.mnemonic in ("ret", "jmp"): break
        s.memo[f] = out; return out
    def after(s, a): return next(iter(MD.disasm(s.read(a, 16), a)), None)
    def jump_after(s, i):
        """the conditional jump that uses a comparison: moves of the vector unit may stand between"""
        for k in MD.disasm(s.read(i.address + i.size, 48), i.address + i.size):
            if k.mnemonic[0] == "j": return k.mnemonic
            if k.mnemonic in ("cmp", "test", "add", "sub", "call", "ret", "and", "or", "comiss"): return ""
        return ""
    def cleans(s, f):
        if f not in s.clean: 
            s.clean[f] = 0; c = s.code(f); n = next((i.operands[0].imm if i.operands else 0 for i in c if i.mnemonic == "ret"), None)
            if n is None and c and c[-1].mnemonic == "jmp" and c[-1].operands[0].type == X.X86_OP_IMM: n = s.cleans(c[-1].operands[0].imm)
            s.clean[f] = n or 0
        return s.clean[f]
    def use(s, f):
        if f not in s.uses: s.uses[f] = Use(s, f)
        return s.uses[f]
    def fate(s, marks, deep=6, seen=frozenset()):
        """{what: value} of a value, followed into the functions it is handed to; "read" gives the largest offset read. "least" (n, argument, M): n bytes, but only when that argument is at least M; it does not count for
        the very call that hands over a constant below M there (0x3B5CAF: 16 bytes asked of 0x3B59D0, which copies 36 behind 'cmp size, 24h / jb')"""
        out = {}
        for w, x in marks:
            if w == "read": out["read"] = max(out.get("read", 0), x)
            elif w == "least": out["read"] = max(out.get("read", 0), x[0])
            elif w == "pass":
                g, k, off = x[:3]; told = dict(x[3]) if len(x) > 3 else {}
                if deep and (g, k) not in seen and g in s.size:
                    for a, b in s.fate([q for q in s.use(g).args.get(k, ()) if not (q[0] == "least" and told.get(q[1][1], 1 << 40) < q[1][2])], deep - 1, seen | {(g, k)}).items():
                        if a == "read": out["read"] = max(out.get("read", 0), b + (off or 0))
                        elif a == "sized": continue
                        else: out.setdefault(a, b)
            else: out.setdefault(w, x)
        return out
    def text(s, a):
        b = s.read(a, 4096); n = b.find(b"\0"); return n + 1 if n > 0 and all(c in (9, 10, 13) or 32 <= c < 256 and c != 127 for c in b[:n]) else 0

# the four functions of retail that walk a list of functions, and the lists they walk: begin and end
RUNS = {0x381CE2: ((0x4B82CC, 0x4B8548), (0x4B854C, 0x4B8560)), 0x381D3A: ((0x4B82C0, 0x4B82C8),), 0x3CB1BA: ((0x4B8564, 0x4B856C), (0x4B8570, 0x4B8578)), 0x37C9F6: ((0x4B857C, 0x4B8584),)}
TURNED = "a start or exit function at another turn"
# tables of one entry that several classes have alike and retail's linker laid together. A third place needs reading first
TOGETHER = {0x4B544C: "HubUser and the nine services", 0x47765C: "FeslStateListener and FeslIdler"}

# the one start function that the offline build does not run although it has its variable: function, its list, the variable, the start value of both programs. Only code compiled with /GS asks for it, and without src/fesl there is none
COOKIE = (0x3CF99C, 0x4B82CC, 0x54DB04, 0xBB40E64E)

class Audit:
    cookie = COOKIE; runs = RUNS; together = TOGETHER
    def __init__(s, retail, ours):
        s.r, s.o = retail, ours; s.pair = collections.defaultdict(dict); s.back = collections.defaultdict(set); s.claimed = collections.defaultdict(set); s.sites = []; s.faults = []; s.other = []; s.known = []; s.match = set(); s.fesl = set(); s.ends = []; s.home = {}; s.alikes = {}; s.copies = {}; s.owned = {}; s.at_name = {}; s.begun = set(); s.gaps = {}; s.prepares = {}; s.let_off = []; s.written = set(); s.third = set(); s.here = []; s.users = collections.defaultdict(set); s.ender = None; s.skip = []; s.late = []; s.oddly = []; s.count = collections.Counter(); s.open = {}; s.same = {}; s.doubt = []; s.called = set(); s.through = set(); s.direct = set(); s.unsure = collections.Counter(); s.lost = []; s.apart = []
    def fault(s, kind, t, v, text):
        f = s.r.owner(t); m = re.match(r"retail (0x[0-9a-f]+)", text)
        if f and f not in s.match and kind != "object cut up" and not (s.o.img.section(v) and s.library(v)): s.known.append((kind, t, v, text)); return
        if m and int(m[1], 16) in s.fesl: s.count["map", "explained: FESL, a stand-in"] += 1; return
        (s.other if s.o.img.section(v) and s.library(v) else s.faults).append((kind, t, v, text))
    def add(s, t, v, why, weak=False):
        """one more sight of retail's place t as our v"""
        if v not in s.pair[t]: s.pair[t][v] = []
        s.pair[t][v].append((why, weak)); s.back[v].add(t)
    # ---- code
    def code(s):
        r, o = s.r, s.o; todo = []; done = set()
        for v, ts in o.named.items():
            for t in ts:
                if t in r.size and o.img.section(v)[5] & 4: todo.append((t, v))
        todo.sort(reverse=True); h = lambda i: struct.unpack_from("<I", i.d, 0x128)[0] ^ ENTRY; todo.append((h(r), h(o.img)))
        while todo:
            t, v = todo.pop()
            if (t, v) in done: continue
            done.add((t, v))
            if t in s.fesl: s.count["code", "stand-in", "explained: FESL, a stand-in: its code says nothing about the original's"] += 1; continue      # its lines are no witness: one made 0x4B3594 the home of a function of ours
            rows, same = s.walk(t, v)
            if v in o.named and t not in o.named[v] and not (same and s.copy(t, v) is not False): continue      # another function: one_map says so. Also one with the same instructions (0x3ABFC0 and 0x3ABE80, brought together by the crossed lines of an open function)
            (s.same if same else s.open)[t, v] = rows
            for a, b, kind, x, y, isaddr in rows:
                if y is not None and (kind == "rel" and r.section(x) or isaddr and x in r.size and x % 16 == 0) and not r.inside(t, x):
                    if o.img.section(y): todo.append((x, y))
    def walk(s, t, v):
        """[(retail place of the operand, ours, kind, value, ours, is ours an address)], and whether all else is equal"""
        r, o = s.r, s.o; rows = []; ins = r.code(t); n = r.size.get(t) or (ins[-1].address + ins[-1].size - t if ins else 0); p = bisect.bisect_right(o.functions, v); end = o.functions[p] if p < len(o.functions) else v + n
        if ins and ins[-1].address + ins[-1].size - t <= end - v < n: n = end - v    # behind the code there are tables and, where the listing knows no better, the next function: ours says where it begins
        b = o.img.read(v, n); a = r.read(t, n); same = len(b) == n; move = v - t; u = lambda b, k: struct.unpack_from("<I", b, k)[0]
        for i in ins if same else ():
            k = i.address - t; f = fields(i); m = bytearray(b[k:k + i.size])
            for off, kind, x in f:
                y = u(b, k + off); m[off:off + 4] = a[k + off:k + off + 4]
                if kind == "rel": y = (y + v + k + i.size) & 0xFFFFFFFF
                rows.append((i.address + off, v + k + off, kind, x, y, v + k + off in o.rel))
            if bytes(m) != a[k:k + i.size]: same = False; break
        if same and ins:
            k = ins[-1].address + ins[-1].size - t
            while k < n:                                                             # tables behind the code
                if k + 4 <= n and r.inside(t, u(a, k)): rows.append((t + k, v + k, "table", u(a, k), u(b, k), v + k in o.rel)); k += 4
                elif a[k] == b[k] or not any(c not in (0x90, 0xCC) for c in a[k:n]): k += 1
                else: same = False; break
        for x, e, z in r.tables.get(t, ()) if same else ():                          # tables that stand apart from the code
            y = x + move
            for q in range(x, e, 4): rows.append((q, q + move, "table", r.u32(q), o.img.u32(q + move), q + move in o.rel))
            if not any(k[2] == "idx" and k[3] == x and k[4] == y for k in rows) or r.read(e, z - e) != o.img.read(e + move, z - e) or any(q + move not in o.rel for q in range(x, e, 4)): same = False
        if same: return rows, True
        key = lambda i, lo, n: (i.mnemonic, re.sub(r"0x[0-9a-f]+", lambda m: "L" if int(m[0], 16) >= 0x10000 else m[0], i.op_str) if not i.group(X.X86_GRP_JUMP) else "")
        mine = []; stop = min(end, v + 4 * n + 64)
        for i in MD.disasm(o.img.read(v, stop - v), v):
            if i.address >= stop: break
            mine.append(i); m = next((x.mem for x in i.operands if x.type == X.X86_OP_MEM), None)
            if m and (m.index or m.base) and v < (m.disp & 0xFFFFFFFF) < stop and i.address + i.disp_offset in o.rel: stop = m.disp & 0xFFFFFFFF
        rows = []; used = set()
        for x, y, l in difflib.SequenceMatcher(None, [key(i, t, n) for i in ins], [key(i, v, n) for i in mine], autojunk=False).get_matching_blocks():
            for i, k in zip(ins[x:x + l], mine[y:y + l]):
                used.add(i.address)
                for (off, kind, p), (of2, kin2, q) in zip(fields(i), fields(k)): rows.append((i.address + off, k.address + of2, kind, p, q, k.address + of2 in o.rel))
        for i in ins:
            if i.address not in used:
                for off, kind, x in fields(i): rows.append((i.address + off, None, kind, x, None, None))
        return rows, False
    def evidence(s):
        """what retail's code names directly, whatever ours does: places it reads or writes, functions it calls"""
        for f in s.r.size:
            for i in s.r.code(f):
                for off, kind, x in fields(i):
                    if kind == "idx" and s.r.data(x): s.through.add(x)
                    if kind == "abs": s.direct.add(x)
                    elif kind == "rel": s.called.add(x)
        for f in s.r.size:                                                           # a place read through a register that holds nothing but this constant
            for (_, a, x), marks in s.r.use(f).sites.items():
                if s.r.data(x) and any(w in ("read", "called") for w in s.r.fate(marks)): s.through.add(x)
        s.starts = {f for f in s.r.size if f in s.called or f % 16 == 0}
    def kind_of(s, f, a, x):
        """pointer or number by the use of this very value in retail: ("pointer" | "number" | "", reason)"""
        i = s.owner.get(a)
        w = s.r.fate(s.r.use(f).sites.get(("const", i, x), ()))
        if "called" in w: return "pointer", "called"
        if "below" in w and w.get("read", 0) <= 0: return "pointer", "read or written from its end down"
        if "read" in w: return "pointer", "read or written through"
        if "end" in w: return "pointer", "end of a run"
        if "arith" in w: return "number", "calculated with: " + str(w["arith"])
        return "", "kept" if "kept" in w else ""
    def like(s, x):
        """does something begin at x by retail's other code or by its contents?"""
        n = s.r.name(x)
        if x in s.starts: return "start of a function"
        if x in s.direct: return "a place other code reads directly"
        if x in s.through: return "a place other code reads through a register or an index"
        if n == ".rdata" and s.r.text(x) > 3 and s.r.read(x - 1, 1) == b"\0": return "start of a text"
        return ""
    def operands(s):
        r, o = s.r, s.o; s.owner = {}; c = s.count
        for weak, group in ((False, s.same), (True, s.open)):
            for (t, v), rows in group.items(): s.compare(t, v, rows, weak)
    def starters(s):
        """the functions that only the start list leads to, and the exit functions they register: their operands are compared like all others. Only those that stand at the same turn with the same code, none of a library"""
        r, o = s.r, s.o; s.at_name = collections.defaultdict(set); s.begun = set(); s.at_turn = []
        for v, ts in o.named.items():
            for t in ts: s.at_name[t].add(v)
        s.lists(); todo = s.at_turn[:]
        while todo:
            t, v = todo.pop()
            if (t, v) in s.same or (t, v) in s.open or t not in r.size or t in s.fesl or s.library(v): continue
            rows, same = s.walk(t, v)
            if not same or v in o.named and t not in o.named[v] and s.copy(t, v) is False: continue
            s.same[t, v] = rows; s.begun.add(t); s.compare(t, v, rows, False)
            todo += [(x, y) for a, b, kind, x, y, isaddr in rows if (kind == "rel" and r.section(x) or isaddr and x in r.size) and not r.inside(t, x) and o.img.section(y)]
    def only_begun(s, t, v, sights):
        """named by nothing but such functions, and no text with equal contents"""
        n = s.r.text(t); return s.behind_begun(a for (a, _), _ in sights) and not (n and s.r.name(t) in (".data", ".rdata") and s.r.read(t, n) == s.o.img.read(v, n))
    def behind_begun(s, places):
        """do these sights go back to such functions alone? An operand says so itself; a word of data as far as the object is named in which it stands. What nobody names, and a ring of data that names itself, does not"""
        todo = list(places); seen = set(); roots = set()
        while todo:
            a = todo.pop()
            if not s.r.data(a): roots.add(s.r.owner(a) in s.begun); continue
            k = bisect.bisect_right(s.anchor, a) - 1; t = s.anchor[k] if k >= 0 else None
            if t in seen: continue
            seen.add(t); more = [x for q in s.pair.get(t, {}).values() for (x, _), _ in q]; todo += more
            if not more: roots.add(False)
        return roots == {True}
    def compare(s, t, v, rows, weak):
                r, o = s.r, s.o; c = s.count; lib = s.library(v); w = "library" if lib else "open" if weak else "same"
                at = {}
                for i in r.code(t):
                    for off, kind, x in fields(i): s.owner[i.address + off] = i.address; at[i.address + off] = i
                for a, b, kind, x, y, isaddr in rows:
                    c["operands", w] += 1
                    if y is None: c["code", w, "undecided: line without a partner"] += 1; s.unsure[t, "code: line without a partner", ""] += 1; continue
                    if isaddr and any(x == q[0] for q in r.tables.get(t, ())): c["code", w, "verified: a table of jumps of the function" if not weak else "declaration: a table of jumps of an open function, its order not compared"] += 1; continue
                    if kind in ("rel", "table") or r.inside(t, x) and isaddr:
                        if r.inside(t, x):
                            if weak or y - v == x - t: c["code", w, "verified: place in the same function"] += 1
                            else: s.fault("jump", a, b, f"to {x - t:#x} of the function, ours to {y - v:#x}")
                            continue
                        if kind == "rel": s.add(x, y, (a, b), weak); c["code", w, "verified: call or jump, target in the map"] += 1; continue
                    image = r.section(x)
                    if isaddr:
                        k, why = s.kind_of(t, a, x) if kind == "imm" else ("pointer", "part of an address in the instruction")
                        if not image: weak or s.fault("address for a number", a, b, f"retail {x:#x} is no place of the program, ours an address"); c["code", w, "difference"] += 1; continue
                        if k == "number": s.fault("address for a number", a, b, f"retail {x:#x} is {why}; ours is the address {y:#x} {o.label(y)}"); c["code", w, "difference"] += 1; continue
                        if why == "end of a run": s.ends.append((x, y, a, b, weak, next(z for w, z in r.use(t).sites["const", s.owner[a], x] if w == "end"))); c["code", w, "verified: end of a run"] += 1; continue
                        if kind == "imm" and at[a].mnemonic == "cmp" and r.jump_after(at[a]) in ("jl", "jb", "jge", "jae", "jle", "jbe", "jg", "ja") or kind == "idx": s.late.append((x, y, a, b, weak, t, kind)); c["code", w, "verified: end of a run" if kind == "imm" else "verified: address, by its use"] += 1; continue
                        if k and why == "read or written from its end down": s.late.append((x, y, a, b, weak, t, "imm")); c["code", w, "verified: end of a run"] += 1; continue
                        s.add(x, y, (a, b), weak); l = s.like(x)
                        c["code", w, "verified: address, by its use" if k else "verified: address, " + l if l else "declaration: address, use not followed"] += 1
                        if not k and not l: s.doubt.append(("address, only by our declaration", a, b, f"{x:#x} {why}"))
                        continue
                    if x != y:
                        if weak: c["code", w, "undecided: other number in an open function"] += 1; s.unsure[a, "code: other number in an open function", f"{y:#x}"] += 1; image and s.like(x) and s.doubt.append(("open function, other value", a, b, f"{x:#x} ours {y:#x}"))
                        else: s.fault("number differs", a, b, f"{x:#x} ours {y:#x}"); c["code", w, "difference"] += 1
                        continue
                    if not image or x < 0x12000: c["code", w, "verified: same number, no place of the program"] += 1; continue
                    if kind == "abs": s.fault("number for an address", a, b, f"{x:#x} is used as a place, ours keeps the number"); c["code", w, "difference"] += 1; continue
                    k, why = s.kind_of(t, a, x) if kind == "imm" else ("", "")
                    if k == "pointer": s.fault("number for an address", a, b, f"{x:#x} is {why}, ours keeps the number"); c["code", w, "difference"] += 1
                    elif k == "number": c["code", w, "verified: same number, calculated with"] += 1
                    elif s.like(x) and (kind == "imm" or r.data(x)): c["code", w, "undecided: same number, but " + s.like(x)] += 1; s.unsure[a, "code: same number, but " + s.like(x), f"{y:#x}"] += 1; s.doubt.append(("number that could be an address", a, b, f"{x:#x} {s.like(x)} {why}"))
                    else: c["code", w, "verified: same number, nothing begins there"] += 1
    def library(s, v):
        k = bisect.bisect_right(s.o.places, v) - 1; return k >= 0 and s.o.places[k] in s.o.lib
    # ---- one map
    def outside(s):
        """an end that a loop compares with, and an index that does not begin at 0, name a place beside their object: they count as a sight of the place only where nothing else says where it is"""
        own = collections.defaultdict(set)
        for (t, v), rows in list(s.same.items()) + list(s.open.items()):
            for a, b, kind, x, y, isaddr in rows:
                if isaddr and kind != "rel" and s.r.data(x): own[t].add((x, y))
        s.beside = []; told = {t: set(vs) for t, vs in s.pair.items() if s.r.data(t)}
        for x, y, _, _, _, _, kind in s.late:
            if kind == "idx" and x not in s.pair: told.setdefault(x, set()).add(y)      # other tables that only an index names
        one = sorted(t for t, vs in told.items() if len(vs) == 1); step = lambda t: next(iter(told[t])) - t
        def between(x, y):
            """an index that begins far from 0 names a place in front of its own table, here inside another one: the places round it agree on where that one lies in ours, and this is not it, but a place close by lies just as far away
            (0x54D37C, a base of the numbers at 0x54D3B0, inside the table of functions 0x54D378)"""
            k = bisect.bisect_left(one, x); front, back = one[max(0, k - 1):k], one[k + (k < len(one) and one[k] == x):][:1]; near = [t for t in one[max(0, k - 20):k + 20] if t != x and abs(t - x) <= 256]
            return bool(front and back) and front[0] in near and back[0] in near and step(front[0]) == step(back[0]) != y - x and any(step(t) == y - x and t in s.pair for t in near)
        for x, y, a, b, weak, t, kind in s.late:
            have = set(s.pair.get(x, ())) | {v for v in s.at_name.get(x, ())}
            if kind == "idx" and not have and x not in s.expected(y) and between(x, y): s.beside.append((x, y, a, b, weak, kind, own[t])); continue
            if y in have or not have and x in s.expected(y) or not have and kind == "idx" and (x in s.expected(y) or not s.expected(y)): s.add(x, y, (a, b), weak)
            else: s.beside.append((x, y, a, b, weak, kind, own[t]))
    def beside_(s):
        T = s.anchor; r = s.r
        for x, y, a, b, weak, kind, own in s.beside:
            k = bisect.bisect_left(T, x); near = [t for t in T[max(0, k - 40):k + 40] if t != x and abs(t - x) <= 256] + [t for t, v in own if t != x and s.home.get(t) == v]
            if any(s.home[t] - t == y - x for t in near): s.count["map", "end of a run: same distance as its object" if kind == "imm" else "index from outside: same distance as its object"] += 1
            elif weak: s.elsewhere(a, b, f"retail {x:#x}, ours {s.o.label(y)}", y)
            else: s.fault("another object or offset", a, b, f"retail {x:#x}, ours {y:#x} {s.o.label(y)}: no object beside it stands at this distance")
    def choose(s):
        """one home for every retail place; more than one is a fault, or a constant with the same contents"""
        r, o = s.r, s.o; s.home = {}
        for v, ts in o.named.items():
            if o.img.section(v) and not o.img.section(v)[5] & 4 or o.img.name(v) in (".data", ".rdata"):
                for t in ts:
                    if r.section(t) and v not in s.pair.get(t, ()): s.claimed[t].add(v)
        for t, vs in s.pair.items():
            if not r.section(t): continue
            strong = {v: len([1 for _, w in q if not w]) for v, q in vs.items()}; best = max(strong, key=lambda v: (strong[v], len(vs[v]), v in s.claimed.get(t, ()))); s.home[t] = best
        for t, vs in s.claimed.items():
            if t not in s.home: s.home[t] = min(vs)
    def elsewhere(s, a, b, text, v): s.doubt.append(("open function names another place", a, b, text)); s.unsure[a, "code: an open function names another place", s.o.label(v)] += 1      # a wrong pointer is no "verified"
    def one_map(s):
        r, o = s.r, s.o; c = s.count; s.copies = {}; s.owned = collections.defaultdict(set)      # what copy() was asked before there was a map does not count
        for t, v in s.home.items(): s.owned[v].add(t)
        def unknown(t, v, site): c["map", "undecided: the same instructions, but what they name is not known"] += 1; s.unsure[site, "code: a function like retail's, but what it names is not known", o.label(v)] += 1
        for x, y, a, b, weak, start in s.ends:                                       # the end of a run belongs to the object it runs over, not to the next one
            h = s.home.get(start)
            if h is None or y - h == x - start: c["map", "end of a run: same distance from its start" if h is not None else "end of a run: start without a partner"] += 1
            elif weak: s.elsewhere(a, b, f"the run from {start:#x} ends at {x:#x}, ours after {y - h:#x} instead of {x - start:#x} bytes", y)
            else: s.fault("another object or offset", a, b, f"the run from {start:#x} ends at {x:#x}, ours after {y - h:#x} instead of {x - start:#x} bytes")
        for t, v in sorted(s.home.items()):                                          # the compiler keeps its strings in .rdata: one that retail has in .data is an object, and what stands behind its first 0 is lost (the characters of the keyboard, 0x4D8E74)
            if r.name(t) == ".data" and any(n.startswith("??_C@") for n in o.sym.get(v, ())): s.fault("a string for an object", t, v, f"{o.label(v)}: retail has it among the objects with start values")
        for t, vs in sorted(s.pair.items()):
            if not r.section(t): continue
            h = s.home[t]; code = t not in r.size or not r.data(t)
            for v, q in vs.items():
                hard = [x for x, w in q if not w]; site, mine = (hard or [q[0][0]])[0]
                names = o.named.get(v); isfun = o.img.section(v) and r.name(t) not in (".data", ".rdata")
                if v != h:
                    alike = s.twin(t, v) if isfun else s.constant(t, v)
                    if alike: c["map", "explained: a second copy with the same contents"] += 1; continue
                    if alike is None: unknown(t, v, site); continue
                    if s.laid(t, v) and s.laid(t, h): c["map", "explained: a table that retail's linker laid together"] += 1; continue
                    if hard: s.fault("two homes", site, mine, f"retail {t:#x} is {v:#x} {o.label(v)} here and {h:#x} {o.label(h)} elsewhere")
                    else:
                        for (a, b), _ in q: s.elsewhere(a, b, f"retail {t:#x}, ours {v:#x} {o.label(v)}, elsewhere {h:#x} {o.label(h)}", v)
                    continue
                w = s.expected(v)
                if not w and isfun and hard and t in r.size and (t, v) not in s.same and t in s.match: s.fault("another object or offset", site, mine, f"retail {t:#x}, ours {o.label(v)} has other code"); continue
                if not isfun and s.only_begun(t, v, q) and (t in w or not w): c["map", "declaration: named by a start function only"] += 1; continue
                if t in w: c["map", "verified: the place agrees with the name"] += 1; continue
                if not w:
                    once = r.name(t) == ".data" and t >= r.d1 and sum(map(len, vs.values())) == 1
                    c["map", "declaration: a place of .bss without a name, seen once" if once else "verified: no name, but contents, code or a second sight agree"] += 1; continue
                alike = isfun and (any(s.equal_code(t, x) for x in w) or s.copy(t, v))
                if alike: c["map", "explained: folded functions"] += 1; continue
                if alike is None: unknown(t, v, site); continue
                if not isfun and s.constant(t, v): c["map", "explained: a second copy with the same contents"] += 1; continue
                if not hard:
                    for (a, b), _ in q: s.elsewhere(a, b, f"retail {t:#x}, ours is {o.label(v)}", v)
                    continue
                s.fault("another object or offset", site, mine, f"retail {t:#x}, ours {v:#x} is {o.label(v)} = {', '.join(hex(x) for x in sorted(w))}")
    def expected(s, v):
        """retail places that our symbols say stand at v"""
        o = s.o
        if v in o.named: return o.named[v]
        k = bisect.bisect_right(o.places, v) - 1
        if k < 0 or o.places[k] not in o.named or o.img.section(o.places[k]) != o.img.section(v): return set()
        p = o.places[k]; return {t + v - p for t in o.named[p]} if o.img.name(p) != ".text" else set()
    def soft(s, t): q = s.pair.get(t); return bool(q) and t not in s.claimed and all(w for l in q.values() for _, w in l)      # seen in aligned lines of open functions only
    def twin(s, t, v): return True if any(s.equal_code(t, x) for x in s.o.named.get(v, ())) or bool(s.back[v] - {t}) and any(s.equal_code(t, x) for x in s.back[v] - {t}) else s.copy(t, v)
    def copy(s, t, v):
        """ours at v is retail's function t: the same instructions, the same numbers, and no place in it that by its name is another one than retail's. A pair that only data led to is not among the operands compared: once two functions that
        differ in a number alone counted as one folded function, and the two exchanged in a table (0x4E9254) were not seen; nor two that differ in what they call or in an address they name"""
        if t not in s.r.size: return False                                          # a constant in a section with code, read as instructions, was compared only as far as those reached
        if (t, v) not in s.copies:
            begun = set(s.copies); s.copies[t, v] = True; rows, ok = s.walk(t, v)    # True while it is asked: a function that calls itself
            for a, b, kind, x, y, isaddr in rows if ok else ():
                q = y - v == x - t if s.r.inside(t, x) and (isaddr or kind in ("rel", "table")) else s.agrees(x, y) if isaddr or kind == "rel" else x == y
                if q is False: ok = False; break
                if q is None: ok = None
            if ok is not True:
                for q in set(s.copies) - begun: del s.copies[q]                      # answers that rested on this True
            s.copies[t, v] = ok
        return s.copies[t, v]
    def agrees(s, x, y):
        """is ours at y retail's place x? True, False, or None: not known. A name on record says it; without one the map does; constants with equal contents are one"""
        e = s.expected(y)
        if x in e or s.constant(x, y): return True
        home = s.home.get(x); mine = s.owned.get(y, ())
        if not e and (home == y or x in mine): return True
        if not e and not s.at_name.get(x) and home is None and not mine: return None
        if x in s.r.size: return True if any(s.equal_code(x, q) for q in e) else s.copy(x, y)
        return False
    def laid(s, t, v):
        """ours at v is one of the equal tables that retail has once, at t: by its name, with the one entry that by its name is retail's, and nothing behind it"""
        o = s.o; k = bisect.bisect_right(o.places, v)
        if t not in s.together or o.img.name(v) != ".rdata" or t not in o.named.get(v, ()) or k == len(o.places) or v not in o.rel: return False
        return s.r.u32(t) in o.named.get(o.img.u32(v), ()) and not any(p in o.rel for p in range(v + 4, o.places[k])) and not any(o.img.read(v + 4, o.places[k] - v - 4))
    def equal_code(s, a, b): n = s.r.size.get(a); return n is not None and n == s.r.size.get(b) and s.r.read(a, n) == s.r.read(b, n)
    def constant(s, t, v):
        """a constant of the compiler: same contents, never written"""
        n = s.literal(v) or s.literal(s.home.get(t)) or 0
        if not n and s.r.name(t) == ".rdata" and s.r.text(t): n = s.r.text(t)
        return bool(n) and s.r.name(t) == ".rdata" and s.r.read(t, n) == s.o.img.read(v, n)
    def literal(s, v):
        for n in s.o.sym.get(v, ()):
            m = re.match(r"__(real|xmm)@([0-9a-f]+)$", n)
            if m: return len(m[2]) // 2
            if n.startswith("??_C@"):
                wide = n.startswith("??_C@_1"); b = s.o.img.read(v, 4096); k = 0
                if not wide: return b.find(b"\0") + 1
                while b[k:k + 2] != b"\0\0" and k < 4094: k += 2
                return k + 2
        return None
    # ---- data
    def data(s):
        r, o = s.r, s.o
        s.outside(); skip = {p for a, b in s.skip for p in range(a, b, 4)}
        for turn in range(12):
            s.choose(); T = sorted(t for t in s.home if r.name(t) in (".data", ".rdata")); V = sorted({s.home[t] for t in T} | {p for p in o.places if o.img.name(p) in (".data", ".rdata")}); new = 0; s.anchor = T
            s.piece = []
            for k, t in enumerate(T):
                v = s.home[t]; x = bisect.bisect_right(V, v); n = min((T[k + 1] if k + 1 < len(T) else BIG) - t, (V[x] if x < len(V) else BIG) - v, r.section(t)[1] + r.section(t)[2] - t); l = s.literal(v); n = min(n, l) if l else n; s.piece.append((t, v, n))
                for p in range((t + 3) & ~3, t + n - 3, 4):
                    q = v + p - t
                    if q in o.rel and p not in skip:
                        w = r.u32(p); u = o.img.u32(q)
                        if r.section(w) and u not in s.pair.get(w, ()): s.add(w, u, (p, q)); new += 1
                        if r.section(w) and w in r.size and w not in s.fesl and (w, u) not in s.same and (w, u) not in s.open and o.img.section(u):
                            rows, same = s.walk(w, u); (s.same if same else s.open)[w, u] = rows
            if not new: break
    def lists(s):
        """lists of functions run in order (the start and the end of the program), RUNS. Compared as an order, not word by word: an entry too few would move all others. "Library, other version" is never said of a function of the game or of FESL (s.written):
        0x3D3240 and 0x3D3250, left out, went with a start function of the SDK that way. Every other row of functions is a table and is compared
        word by word: until (PM) any two places named by one function were taken for a list, 49 tables of FESL with them, and an exchanged entry there was not seen. A list that is not found is an incomplete check"""
        r, o = s.r, s.o; s.skip = []; c = s.count; s.turned = []; s.unfound = {(t, a, b) for t, l in s.runs.items() for a, b in l}
        for (t, v), rows in sorted(s.same.items()):
            if t not in s.runs: continue
            z = {x: y for p, q, kind, x, y, isaddr in rows if kind == "imm" and isaddr and r.data(x)}
            for a, b in s.runs[t]:
                if a not in z or b not in z or (t, a, b) not in s.unfound: continue
                s.unfound.discard((t, a, b)); alone = [], []
                va, vb = z[a], z[b]; s.skip += [(a, b)]; A = [(p, r.u32(p)) for p in range(a, b, 4) if r.u32(p)]; B = [(p, o.img.u32(p)) for p in range(va, vb, 4) if o.img.u32(p)]; best = {}
                for i in range(len(A), -1, -1):
                    for k in range(len(B), -1, -1):
                        if i == len(A) or k == len(B): best[i, k] = 0
                        else: best[i, k] = max(best[i + 1, k], best[i, k + 1], 1 + best[i + 1, k + 1] if s.alike(A[i][1], B[k][1]) else 0)
                i = k = 0
                while i < len(A) or k < len(B):
                    if i < len(A) and k < len(B) and s.alike(A[i][1], B[k][1]) and best[i, k] == 1 + best[i + 1, k + 1]:
                        if B[k][0] in o.rel:
                            if s.library(B[k][1]): s.keep(A[i][1], B[k][1], (A[i][0], B[k][0]))
                            else: s.add(A[i][1], B[k][1], (A[i][0], B[k][0])); s.at_turn.append((A[i][1], B[k][1]))
                        c["start and end", "verified: the same function at the same turn"] += 1; i += 1; k += 1
                    elif i < len(A) and k < len(B) and s.library(B[k][1]) and best[i + 1, k + 1] == best[i, k] and A[i][1] not in s.match and A[i][1] not in s.written: c["start and end", "explained: library, other version"] += 1; i += 1; k += 1
                    elif k == len(B) or i < len(A) and best[i + 1, k] >= best[i, k + 1]:
                        why = s.useless(A[i][1]); c["start and end", "explained: only for " + why if why else "difference"] += 1
                        if not why: alone[0].append(A[i])
                        else: s.let_off.append((A[i][0], va, a, A[i][1], why))
                        i += 1
                    else: c["start and end", "difference"] += 1; alone[1].append(B[k]); k += 1
                for p, f in alone[0]:
                    q = next((x for x in alone[1] if s.alike(f, x[1])), None)
                    if q: alone[1].remove(q); q[0] in o.rel and s.keep(f, q[1], (p, q[0])); s.turned.append((p, q[0], o.label(q[1])))                  # the same function, once on each side: a fault, unless config/linkaudit_known.csv has this PLACE with its reason
                    else: s.faults.append(("not run at the start or end", p, va, f"retail {f:#x} of the list {a:#x} has no partner at its turn"))
                for p, f in alone[1]: (s.other if s.library(f) else s.faults).append(("not run at the start or end", a, p, f"ours runs {o.label(f)}, which retail does not run there"))
    def keep(s, w, u, why):
        s.add(w, u, why)
        if (w, u) not in s.same and (w, u) not in s.open and w in s.r.size: rows, same = s.walk(w, u); (s.same if same else s.open)[w, u] = rows
    def alike(s, w, u):
        """the same function by its code and by every place it names that has a name of ours"""
        if (w, u) not in s.alikes:
            rows, same = s.walk(w, u); ok = same
            for a, b, kind, x, y, isaddr in rows if same else ():
                if isaddr or kind == "rel":
                    if s.at_name.get(x) and y not in s.at_name[x] or s.expected(y) and x not in s.expected(y): ok = ok and (s.constant(x, y) or kind == "rel" and s.walk(x, y)[1])
                    elif kind == "imm" and x in s.r.size and not s.r.inside(w, x) and y not in s.o.named: ok = ok and s.walk(x, y)[1]
                elif x != y: ok = False
            s.alikes[w, u] = ok or w == u or w in s.o.named.get(u, ())
        return s.alikes[w, u]
    def useless(s, w):
        """does everything it prepares belong to functions of retail that ours has not? Not when ours has one of the places itself: that nobody reads them BY NAME says nothing, a list of tags leads to them as well.
        A start function of FESL is let off where the stand-in answers for the library: the places are there then for the game's own tables, and empty"""
        r = s.r; own = {t for t, v in s.same} | {t for t, v in s.open}; readers = set(); at_end = [q[0][2] for _, g, given in r.use(w).calls for q in given.values() if q[0][0] == "const" and q[0][2] in r.size]
        mine = {x for f in [w] + at_end for i in r.code(f) for off, kind, x in fields(i) if kind != "rel" and r.data(x) and r.name(x) == ".data"}
        if not s.users:
            for f in r.size:
                for i in r.code(f):
                    for off, kind, x in fields(i):
                        if kind != "rel" and r.data(x): s.users[x].add(f)
        listed = {w} | {q for a, b in s.skip for q in (r.u32(p) for p in range(a, b, 4))}
        for x in mine: readers |= {f for f in s.users[x] if f not in listed and f not in s.enders() and f not in s.fesl}
        calls = {x for f in [w] + at_end for i in r.code(f) for off, kind, x in fields(i) if kind == "rel" and not r.inside(f, x)}
        if at_end and not mine and all(i.mnemonic in ("ret", "nop") for f in at_end for i in r.code(f)): return "nothing: it registers an empty function"
        s.prepares[w] = mine
        if w not in s.fesl and any(s.at_name.get(x) or s.pair.get(x) for x in mine): return ""
        if mine and not readers or readers and not readers & own: return "functions that ours has not"
        if readers and readers & own and all(s.library(v) for t, v in list(s.same) + list(s.open) if t in readers): return "functions that ours has not and the C library"
        return "functions that ours has not" if calls & s.fesl else ""
    def left_out(s):
        """a start function that was let off, when the map stands: is one of its places in ours after all?"""
        for p, va, a, w, why in s.let_off:
            has = sorted(x for x in s.prepares.get(w, ()) if x in s.home)
            if w not in s.fesl and has:
                s.count["start and end", "explained: only for " + why] -= 1; s.count["start and end", "difference"] += 1
                s.faults.append(("not run at the start or end", p, va, f"retail {w:#x} of the list {a:#x} is left out, though ours has what it prepares: {', '.join(map(hex, has[:3]))}"))
    def not_run_here(s):
        """the fault at COOKIE becomes a line of its own, neither explained nor verified, when ALL hold: the stand-in answers for the whole library; neither the function nor the check of the cookie is in ours; every word of ours that names the
        variable lies in a function of the C library; it starts with the value of the original. Else it stays the fault it is"""
        o = s.o; w, a, x, value = s.cookie; k = next((k for k, f in enumerate(s.faults) if f[0] == "not run at the start or end" and f[3].startswith(f"retail {w:#x} of the list {a:#x} has no partner")), None)
        if k is None: return
        names = {n.lstrip("_"): v for v, ns in o.sym.items() for n in ns}; v = names.get("security_cookie"); file = {p: f for (f, n), p in o.obj.items()}
        def owner(p): i = bisect.bisect_right(o.places, p) - 1; return file.get(o.places[i], "") if i >= 0 and (o.img.section(p) or [0] * 6)[5] & 4 and o.img.name(p) not in (".data", ".rdata") else ""
        if v is None or not s.third or not s.third <= s.fesl or "security_init_cookie" in names or "@__security_check_cookie@4" in names: return
        if s.r.u32(x) != value or o.img.u32(v) != value or not all(owner(p).startswith("libc:") for p in o.rel if v <= (o.img.u32(p) or 0) < v + 4): return
        s.here.append(s.faults.pop(k)); s.count["start and end", "difference"] -= 1; s.count["start and end", "not run here, but by the original"] += 1
    def enders(s):
        """functions the initialisers register to be run at the end"""
        if s.ender is None: s.ender = {q[0][2] for a, b in s.skip for w in (s.r.u32(p) for p in range(a, b, 4)) if w in s.r.size for _, g, given in s.r.use(w).calls for q in given.values() if q[0][0] == "const" and q[0][2] in s.r.size}
        return s.ender
    def words(s):
        r, o = s.r, s.o; c = s.count; covered = {n: bytearray(r.lo[n][2] - r.lo[n][0]) for n in (".data", ".rdata")}
        kinds = collections.defaultdict(set); touched = bytearray(r.d2 - r.d1)
        for f in r.size:                                                             # bytes of .bss that retail's code reads or writes by their own address
            for i in r.code(f):
                for off, kind, x in fields(i):
                    if kind == "abs" and r.d1 <= x < r.d2: n = next((q.size for q in i.operands if q.type == X.X86_OP_MEM), 4) or 4; touched[x - r.d1:x - r.d1 + n] = b"\1" * len(touched[x - r.d1:x - r.d1 + n])
        for a, b in s.ext:
            if a >= r.d1: touched[a - r.d1:b - r.d1] = b"\1" * (b - a)
        for t, v, n in s.piece:
            if t >= r.d1 and r.name(t) == ".data": z = sum(touched[t - r.d1:t - r.d1 + n]); c[".bss", "verified: bytes retail's code reaches by their own address or as one object"] += z; c[".bss", "declaration: bytes only our map gives to an object"] += n - z; kinds[".bss", t].add("declaration" if z < n - 3 else "verified")
        reached = {n: bytearray(r.lo[n][2] - r.lo[n][0]) for n in (".data", ".rdata")}      # by retail alone: the first word of a place that is named or pointed to, functions side by side behind it, and all of an extent
        for t in s.pair:
            if r.data(t):
                m = reached[r.name(t)]; lo = r.lo[r.name(t)][0]; k = t - lo; m[k:k + 4] = b"\1" * len(m[k:k + 4]); p = t
                while p % 4 == 0 and r.u32(p) in s.starts: m[p - lo:p - lo + 4] = b"\1" * 4; p += 4
        for a, b in s.ext: m = reached[r.name(a)]; lo = r.lo[r.name(a)][0]; m[a - lo:b - lo] = b"\1" * (b - a)
        for t, v, n in s.piece:
            sec = r.name(t); m = covered[sec]; lo = r.lo[sec][0]; m[t - lo:t - lo + n] = b"\1" * n
            if t >= r.d1 and sec == ".data": continue
            a, b, fine = s.odd(t, v, n); lib = s.library(v); k = -t % 4
            if a[:k] != b[:k]: s.fault("byte differs", t, v, o.label(v))
            if n > k and a[k + (n - k) // 4 * 4:] != b[k + (n - k) // 4 * 4:]: s.fault("byte differs", t + n - 1, v + n - 1, o.label(v))
            last = max((p for p in range(t + k, t + n - 3, 4) if any(b[p - t:p - t + 4])), default=0)      # behind the last word that is not 0 in ours our object may simply end
            cut = None
            for p in range(t + k, t + n - 3, 4):
                q = v + p - t; w = struct.unpack_from("<I", a, p - t)[0]; u = struct.unpack_from("<I", b, p - t)[0] if p - t + 4 <= len(b) else None; x = r.section(w); say = lambda y: (c.update([(sec, y)]), kinds[sec, t].add(y.split(":")[0]), y.startswith("undecided: ") and s.unsure.update([(cut if "ours ends" in y else p, "data: " + y[11:], "")]))
                if any(x <= p < y for x, y in s.skip): say("verified: a list of functions, compared as an order"); continue
                if p in fine and w == u: say("verified: part of an address that begins at no aligned word, the same place"); continue
                if lib and (w != u or q in o.rel): say("explained: inside a library" if q in o.rel or not x else "explained: library, other version"); continue
                if q in o.rel:
                    if not x: s.fault("address for a number", p, q, f"retail {w:#x}, ours an address {o.label(u)}"); say("difference")
                    else: l = "start of a function" if w in s.starts else s.like(w); say("verified: address, " + (l or "of a place nothing else shows") if l else "declaration: address, nothing else shows a start there"); l or s.doubt.append(("address in data, only by our declaration", p, q, f"{w:#x}"))
                elif u is None: say("undecided: our section ends before it")
                elif w != u:
                    what = f"retail {w:#x}{' = ' + s.like(w) if x and s.like(w) else ''}, ours {u:#x}, in {o.label(q)}"
                    if s.soft(t): say("undecided: seen in open functions only"); s.doubt.append(("open function names another place", p, q, what))
                    elif u or p < last or reached[sec][p - lo]: s.fault("value differs" if u else "entry missing", p, q, what); say("difference")
                    else: cut = cut or p; say("undecided: ours ends before this value, nothing in retail is seen to reach it"); s.doubt.append(("retail value behind the end of our object", p, q, what))
                elif not w: say("verified: 0 on both sides")
                elif x and w >= 0x12000 and s.like(w) and not r.text(p) and w % 4 == 0 | (r.name(w) == ".rdata" and w % 4): say("undecided: same number, but " + s.like(w)); s.doubt.append(("number in data that could be an address", p, q, f"{w:#x} {s.like(w)} in {o.label(q)}"))
                else: say("verified: same value" + (", in the range of the program, nothing begins there" if x and w >= 0x12000 else ""))
        s.bare = []; orphan = collections.defaultdict(set); paired = ({t for t, v in s.same} | {t for t, v in s.open}) - s.fesl
        for f in r.size:
            for i in r.code(f):
                for off, kind, x in fields(i):
                    if kind != "rel" and r.data(x): orphan[x].add(f)
        named = sorted(orphan)
        for sec, m in covered.items():
            lo = r.lo[sec][0]; end = r.lo[sec][1]
            for x in re.finditer(rb"\0+", bytes(m)):
                a, b = lo + x.start(), lo + x.end()
                if a < end:
                    z = r.read(a, min(b, end) - a); n = sum(1 for i in range(0, len(z) - 3, 4) if any(z[i:i + 4])); fs = set().union(*(orphan[y] for y in named[bisect.bisect_left(named, a):bisect.bisect_left(named, min(b, end))]))
                    w = "explained: only named by retail functions that are not in ours (FESL, unused libraries)" if fs and not fs & paired else "undecided: without a partner, named by functions that ours has" if fs else "explained: the linker's record for the debugger, named by nothing" if debug_record(z) else "undecided: without a partner, named by no code"
                    c[sec, w + ", not 0"] += n; c[sec, w + ", 0"] += len(z) // 4 - n
                    if w.startswith("undecided: "): s.gaps[a, "data: " + w[11:]] = a + len(z) if any(z[len(z) & ~3:]) else a + (len(z) & ~3); s.unsure[a, "data: " + w[11:], ""] += len(z) // 4 + any(z[len(z) & ~3:])      # fewer than 4 bytes behind the last word: they count if one is not 0
                    if n: s.bare.append((a, len(z), n, w))
                if b > end: c[".bss", "undecided: bytes without a partner"] += b - max(a, end); s.unsure[max(a, end), ".bss: bytes without a partner", ""] += b - max(a, end); s.gaps[max(a, end), ".bss: bytes without a partner"] = b
        for (sec, t), k in kinds.items(): c["objects", sec, next(x for x in ("difference", "undecided", "declaration", "explained", "verified") if x in k)] += 1
        # a place retail's code or data names and ours has nowhere
        s.lost = sorted(x for x in s.direct if r.data(x) and x not in s.home and not covered[r.name(x)][x - r.lo[r.name(x)][0]]) if s.direct else []
    def odd(s, t, v, n):
        """(retail's bytes of this piece, ours, the words of retail that hold a part of an address of ours that begins at no aligned word and is right). Such an address (rows of 6 bytes, 0x54C310) was compared as plain bytes: named when it was right, passed over in a
        library when it was wrong. Right is only what leads to the same object at the same distance; its bytes then become the same number on both sides, and not 0, or a value lost in front of it would look like the end of the object (a fault made "undecided").
        One that leads elsewhere is a fault wherever it lies. Where retail has no address there is nothing to follow: the bytes stay as they are, and the place is printed"""
        r, o = s.r, s.o; a, b = bytearray(r.read(t, n)), bytearray(o.img.read(v, n)); fine = set()
        for q in range(v - 3, v + n):                                                # also one that begins in front of the piece or ends behind it
            p = t + q - v
            if q not in o.rel or p % 4 == 0: continue
            w = r.u32(p); u = o.img.u32(q)
            if w is None or u is None: continue
            i = bisect.bisect_right(s.piece, (w, BIG, BIG)) - 1; T, V, N = s.piece[i] if i >= 0 else (0, 0, 0)
            if T <= w < T + N and u == V + w - T:
                for z in range(max(p, t), min(p + 4, t + n)):
                    if z - t < len(b): a[z - t] = b[z - t] = 1
                fine |= {z & ~3 for z in range(max(p, t), min(p + 4, t + n))}
                if q >= v: s.oddly.append((p, q, w, u, True))
            elif q >= v:
                s.oddly.append((p, q, w, u, False))
                if r.section(w): s.fault("another object or offset", p, q, f"retail {w:#x}, ours {u:#x} {o.label(u) if o.img.section(u) else ''}: an address that begins at no aligned word")
        return bytes(a), bytes(b), fine
    # ---- extents and borders
    def extents(s):
        r = s.r; out = {}
        def put(a, b, site, why):
            if r.data(a) and a < b <= a + (1 << 21) and r.data(b - 1) and r.name(a) == r.name(b - 1): out.setdefault((a, b), (site, why))
        for f in r.size: r.use(f)
        for f in r.size:
            u = r.use(f)
            for a, b, site, why in u.extents: put(a, b, site, why)
            for (_, site, x), marks in u.sites.items():
                if r.data(x):
                    w = r.fate(marks)
                    if w.get("read", 0) > 4: put(x, x + w["read"], site, "read or written this far from its start")
            for site, g, given in u.calls:
                xs = [(k, v[0][2]) for k, v in given.items() if v[0][0] == "const" and v[1] == 0]
                for k, x in xs:
                    if not r.data(x) or k not in range(6): continue
                    for l, n in xs:
                        if l in range(6) and l != k and 4 < n < 0x12000:
                            if s.length(g, k, l): put(x, x + n, site, f"handed to {g:#x} with this length")
                            elif s.keeps(g, k, l): put(x, x + n, site, f"handed to {g:#x}, which keeps start and length for a filling or copy")
        s.ext = out
    def length(s, g, k, l, deep=4):
        """does g run over argument k for as many bytes as argument l says? g, or what it hands both to, fills or copies"""
        key = g, k, l
        if key not in s.lens:
            s.lens[key] = False; u = s.r.use(g) if g in s.r.size else None
            if u:
                a, b = u.args.get(k, ()), u.args.get(l, ()); p = {(x[0], x[1]) for w, x in a if w == "pass"}; q = {(x[0], x[1]) for w, x in b if w == "pass"}
                s.lens[key] = ("sized", l) in a or deep > 0 and any(s.length(h, m, n, deep - 1) for h, m in p for h2, n in q if h == h2 and m != n and isinstance(m, int) and isinstance(n, int))
        return s.lens[key]
    def keeps(s, g, k, l):
        """g stores both at two places from which other code takes the start and the length of a filling or a copy"""
        u = s.r.use(g); return any(w == "kept" and (x & 0xFFFFFFFF, y & 0xFFFFFFFF) in s.r.ranges for w, x in u.args.get(k, ()) for v, y in u.args.get(l, ()) if v == "kept")
    def borders(s):
        r, o = s.r, s.o; T = s.anchor; c = s.count; bad = {}; inside = bytearray(len(T))
        for (a, b), (site, why) in sorted(s.ext.items()):
            i = bisect.bisect_left(T, a); k = bisect.bisect_left(T, b)
            if i == len(T) or T[i] != a: c["extent", "undecided: its start has no partner"] += 1; s.unsure[a, "extent: its start has no partner", ""] += 1; continue
            v = s.home[a]; wrong = [t for t in T[i:k] if s.home[t] - v != t - a and not s.soft(t)]
            for m in range(i, k - 1): inside[m] = 1
            sec = o.img.section(v); e = [p for p in o.places[bisect.bisect_right(o.places, v):bisect.bisect_left(o.places, v + b - a)] if p in o.named and a + p - v not in o.named[p]] if sec else []
            if s.constant(a, v): c["extent", "explained: a constant"] += 1; continue
            if wrong or e or not sec or v + b - a > sec[1] + sec[2]:
                c["extent", "difference"] += 1; bad.setdefault((site, a), []).append((b, why, wrong, e))
            else: c["extent", "verified: whole in ours"] += 1
        for (site, a), l in bad.items():
            b, why, wrong, e = max(l, key=lambda x: x[0]); s.fault("object cut up", site, s.home[a], f"retail {a:#x} to {b:#x} ({b - a} bytes) is one: {why}; in ours {', '.join(hex(t) for t in wrong[:6]) or 'none'} of it stand elsewhere, {len(e)} other objects lie in it ({', '.join(o.label(p) for p in e[:4])})")
        for m in range(len(T) - 1):
            sec = ".bss" if T[m] >= r.d1 else r.name(T[m]); stiff = s.home[T[m + 1]] - s.home[T[m]] == T[m + 1] - T[m]
            c["border", sec, "verified: inside one object by retail" + ("" if stiff else ", broken") if inside[m] else "verified: same distance as in retail" if stiff else "declaration: other distance, retail shows no object across it"] += 1
    def other_code(s):
        """a function we call a match that is not the same in the finished program"""
        done = {t for t, v in s.same}
        for t, v in s.open:
            if t in s.match and t not in done: s.faults.append(("other code in a function called a match", t, v, s.o.label(v)))
    def header(s):
        """what the loader is told: stack, heap, flags, thread storage, sections, kernel functions, libraries, certificate. Keys are compared, never shown"""
        r, o = s.r, s.o.img; h = lambda i, x: struct.unpack_from("<I", i.d, x)[0]; c = s.count
        def same(what, a, b, at=0):
            if a == b: c["header", "verified: the same as in retail"] += 1
            else: s.faults.append(("header", at, at, what)); c["header", "difference"] += 1
        for x, n in ((0x124, "flags for the start"), (0x130, "size of the stack"), (0x134, "heap, reserved"), (0x138, "heap, committed"), (0x11C, "number of sections")): same(f"{n}: retail {h(r, x):#x}, ours {h(o, x):#x}", h(r, x), h(o, x), x)
        a, b = (struct.unpack("<6I", i.read(h(i, 0x12C), 24)) for i in (r, o)); same("thread storage: template, zeros behind it, flags", (a[1] - a[0], a[4:]), (b[1] - b[0], b[4:]), 0x12C); same("thread storage: callbacks", bool(a[3]), bool(b[3]), 0x12C)
        for x, y in zip(r.sections, o.sections): same(f"section {x[0]}, ours {y[0]}: name or flags {x[5]:#x}, {y[5]:#x}", (x[0], x[5] & 0xF), (y[0], y[5] & 0xF)); c["header", "explained: a page shared with the neighbour"] += x[5] != y[5]
        kernel = lambda i: sorted(iter_words(i, h(i, 0x158) ^ KERNEL)); a, b = kernel(r), kernel(o); same(f"kernel functions: only retail {[x & 0xFFFF for x in a if x not in b]}, only ours {[x & 0xFFFF for x in b if x not in a]}", set(b) - set(a), set())
        c["header", f"explained: kernel functions only retail's unused libraries ask for"] += len(set(a) - set(b))
        libs = lambda i: {i.d[k:k + 8].rstrip(b"\0"): i.d[k + 8:k + 14] for k in range(h(i, 0x164) - i.base, h(i, 0x164) - i.base + 16 * h(i, 0x160), 16)}; a, b = libs(r), libs(o)
        for n in sorted(a | b): 
            if n in a and n in b: same(f"library {n.decode('latin1')}: version {struct.unpack('<3H', a[n])}, ours {struct.unpack('<3H', b[n])}", a[n], b[n])
            else: c["header", f"explained: library {n.decode('latin1')} only in {'retail' if n in a else 'ours'}"] += 1
        a, b = (i.d[h(i, 0x118) - i.base:] for i in (r, o))
        for x, n, what in ((0, 4, "size"), (8, 4, "title"), (0x5C, 64, "other titles"), (0x9C, 4, "media"), (0xA0, 4, "region"), (0xA4, 4, "ratings"), (0xA8, 4, "disc"), (0xAC, 4, "version"), (0xB0, 16, "LAN key"), (0xC0, 16, "signature key"), (0xD0, 256, "keys of other titles")): same("certificate: " + what, a[x:x + n], b[x:x + n], x)
    def undecided(s):
        """{(retail place, kind, what ours names there): how many}: all that was not decided, with what the program lacks and what differs where we do not claim a match"""
        out = collections.Counter(s.unsure)
        for x in s.lost: out[x, "a place retail's code reads, ours has it nowhere", ""] += 1
        for x in s.apart: out[x, "called a match, in the program, no length in the list of functions: code not compared here" if x in s.pair else "called a match, not in the final program", ""] += 1
        for l, w in ((s.other, "library of the SDK: "), (s.known, "function that does not match: ")):
            for k, t, v, x in l: out[t, w + k, s.o.label(v) if s.o.img.section(v) else ""] += 1
        return collections.Counter({k: n for k, n in out.items() if n})
    def run(s):
        s.lens = {}; s.header(); s.code(); s.other_code(); s.evidence(); s.operands(); s.starters(); s.data(); s.one_map(); s.left_out(); s.beside_(); s.extents(); s.words(); s.borders(); s.not_run_here(); return s

def label(o, v):
    k = bisect.bisect_right(o.places, v) - 1
    if k < 0: return "?"
    p = o.places[k]; n = o.sym[p][0]; n = min(x for x in o.sym[p] if x.startswith("$")) if n.startswith("$") else n; return n if p == v else f"{n}+{v - p:#x}"
Ours.label = label

def known(p=None):
    """{(place, kind, what ours names): (how many, reason)} of config/linkaudit_known.csv; a place without a reason of its own or of its kind explains nothing"""
    p = p or j("config", "linkaudit_known.csv"); rows = list(csv.DictReader(open(p, encoding="utf-8", newline=""))) if os.path.exists(p) else []; why = {x["kind"]: x["reason"].strip() for x in rows if not x.get("address", "").strip()}
    return {(int(x["address"], 16), x["kind"], x["ours"]): (int(x["count"]), x["reason"].strip() or why.get(x["kind"], "")) for x in rows if x.get("address", "").strip() and (x["reason"].strip() or why.get(x["kind"]))}
def libraries(img):
    """{library: revision} of the header of a finished program"""
    u = lambda o: struct.unpack_from("<I", img.d, o)[0]; n, p = u(0x160), u(0x164) - img.base
    return {img.d[p + 16 * i:p + 16 * i + 8].rstrip(b"\0").decode("latin1"): struct.unpack_from("<H", img.d, p + 16 * i + 14)[0] & 0x1FFF for i in range(n)}
def right_libraries(img):
    """are the libraries of this program those of config/sdk.csv, by their revisions? The list of undecided places is made for them and says nothing about a program with others (an older build)"""
    got = {k: v for k, v in libraries(img).items() if k in KIT}; return bool(got) and all(KIT[k] == v for k, v in got.items())
KIT = {"D3D8": 15, "XGRAPHC": 9, "DSOUND": 11, "XONLINES": 15, "XVOICE": 4}      # as retail has them
SPAN = ("data: without a partner", ".bss: bytes without a partner")
DIFFERS = ("code: line without a partner", "code: an open function names another place", "code: other number in an open function", "function that does not match")      # what comes from other code: a row for it serves only while the function does not match
def ends(p=None):
    """{(place, kind, ""): end} of the rows of gaps: their column "end", else as far as their number reaches"""
    p = p or j("config", "linkaudit_known.csv"); rows = list(csv.DictReader(open(p, encoding="utf-8", newline=""))) if os.path.exists(p) else []
    return {(int(x["address"], 16), x["kind"], x["ours"]): int(x["end"], 16) if (x.get("end") or "").strip() else int(x["address"], 16) + int(x["count"]) * (1 if x["kind"].startswith(".bss") else 4) for x in rows if x.get("address", "").strip() and x["kind"].startswith(SPAN)}
def weigh(got, listed, gaps={}, ends={}, state=lambda a: ""):
    """({place: how many more than the list has}, {place: how many fewer}): one that is gone never pays for a new one. A gap passes when every byte of it lies in ONE row of its kind, whatever the numbers say.
    state: "match", "open" or "" of the function a place lies in: a row serves no function that matches, and for an open one its number has to be the very one"""
    n = lambda k: listed.get(k, (0, ""))[0]; new = {}; used = set()
    for k, v in got.items():
        if (k[0], k[1]) in gaps:
            row = next((q for q, e in ends.items() if q in listed and q[1:] == k[1:] and q[0] <= k[0] and gaps[k[0], k[1]] <= e), None)
            if row: used.add(row)
            else: new[k] = v
        else:
            how = state(k[0]) if k[1].startswith(DIFFERS) else ""
            if how == "match": new[k] = v
            elif v > n(k): new[k] = v - n(k)
            elif how == "open" and v < n(k): new[k] = n(k) - v
    return new, {k: n(k) - got.get(k, 0) for k in listed if k not in used and (n(k) > got.get(k, 0) or k in ends and gaps)}
def turns(turned, listed):
    """(the start functions at another turn that no row of the list has, the rows that serve): by place and by what ours names there, each row once"""
    left = {k: n for k, (n, _) in listed.items()}; new = []; used = []
    for p, q, name in turned:
        k = p, TURNED, name
        if left.get(k, 0) > 0: left[k] -= 1; used.append(k)
        else: new.append((TURNED, p, q, f"ours runs {name} in the same list, but at another turn than retail"))
    return new, used
def save(p, got):
    with open(p, "w", newline="", encoding="utf-8") as f: w = csv.writer(f); w.writerow(["address", "kind", "ours", "count", "reason"]); w.writerows((f"{t:#x}", k, o, n, "") for (t, k, o), n in sorted(got.items()))

def lengths(size, listed, rows, read=None):
    """{address: length} of the matching functions that this tool finds no start for (they stand behind the table of jumps of another one): check.py has compared these bytes. A start inside a listed function is not taken, nor a length behind which anything but filling stands before the next known start (read: the bytes of retail)"""
    at = sorted(listed); inside = lambda t: (k := bisect.bisect_right(at, t) - 1) >= 0 and t < at[k] + listed[at[k]]
    got = {t: int(x["size"]) for x in rows for t in [int(x["address"], 16)] if t not in size and not inside(t)}; known = sorted({*size, *got})
    def whole(t):
        k = bisect.bisect_right(known, t); end = t + got[t]; to = known[k] if k < len(known) else end
        return end <= to and not set(read(end, to - end)) - {0x90, 0xCC, 0}
    return {t: n for t, n in got.items() if read is None or whole(t)}
def exceptions(code, lo, rdata, at):
    """{address: length} of the pieces of code the compiler makes for exceptions, as the program states them itself: a record (0x19930520, number, address of the list) names the pieces that clean up, a handler "mov eax, record; jmp" names its record. They
    begin on no multiple of 16, so the search for gaps took several for one function, and four handlers that match (0x3D18C8 on) were compared by nobody"""
    word = lambda a: struct.unpack_from("<I", rdata, a - at)[0] if at <= a <= at + len(rdata) - 4 else 0; out = {}
    records = {at + m.start() for m in re.finditer(re.escape(struct.pack("<I", 0x19930520)), rdata) if (at + m.start()) % 4 == 0}
    for m in re.finditer(rb"\xb8(....)\xe9", code[:-4], re.S):
        if struct.unpack("<I", m[1])[0] in records: out[lo + m.start()] = 10
    for f in records:
        for k in range(min(word(f + 4), 4096)):
            x = word(word(f + 8) + 8 * k + 4)
            if lo <= x < lo + len(code) and x not in out:
                n = 0; far = x                                                       # a piece under a condition jumps over its "jmp" to a "ret" (0x3D1C4E)
                for i in MD.disasm(code[x - lo:x - lo + 256], x):
                    n += i.size
                    if i.mnemonic in ("jmp", "ret") and x + n > far: out[x] = n; break
                    if i.mnemonic[0] == "j" and i.mnemonic != "jmp" and i.op_str.startswith("0x"): far = max(far, int(i.op_str, 16))
    return out
def debug_record(z):
    """length of the record a linker leaves for the debugger ("RSDS", 20 bytes, the path of its file), by its form alone; 0: it is none"""
    e = z.find(b"\0", 24); return e + 1 if z[:4] == b"RSDS" and e > 24 and z[24:e].lower().endswith(b".pdb") and not any(z[e:]) else 0
def main():
    a = sys.argv; opt = lambda n, d: a[a.index(n) + 1] if n in a else d
    if len(a) < 2: print(__doc__); return 2
    import check
    if opt("--list", None) and not check.below_build(opt("--list", None)): print("NOT PROCESSED: --list has to lie below build/: it holds values of the original"); return 2      #
    if opt("--undecided", None) and not check.below_build(opt("--undecided", None)): print("NOT PROCESSED: --undecided has to lie below build/; the list itself is written by hand from it, each row with its reason"); return 2
    starts = {}; more = j("config", "functions.csv")                         # where the functions of the retail file start, and their sizes
    if not os.path.exists(more): undone("config/functions.csv is missing")
    for f in ("default.xbe", "game.exe", "game.map", "link.rsp"):
        if not os.path.exists(os.path.join(a[1], f)): undone(f"{f} is missing in {a[1]}: no linked program there")
    for x in csv.DictReader(open(more)): x["size"] and x["kind"] != "part" and starts.__setitem__(int(x["address"], 16), int(x["size"]))      # a part lies inside another function
    for x in csv.DictReader(open(j("config", "audit_functions.csv"))): starts.pop(int(x["address"], 16), None) if not x["size"] else starts.__setitem__(int(x["address"], 16), int(x["size"]))      # the first list, made before our source: where it says something else, it goes before
    import sdk; img_ = Image(os.path.join(a[1], "default.xbe"))
    if not right_libraries(img_): undone(f"this program was linked with other libraries than those of config/sdk.csv: {libraries(img_)}")
    if sdk.made_for() != sdk.NAME: undone(f"build/lib_symbols.txt was made for {sdk.made_for()}, not for {sdk.NAME}: python tools/libcheck.py")
    claim = names(); lib = collections.defaultdict(set)
    for l in open(j("build", "lib_symbols.txt")):
        q = l.split()
        if "CONFLICT" not in l: lib[q[1].lstrip("_")].add(int(q[0], 16))
    for n, t in lib.items():
        if len(t) == 1 and not n.startswith("$"): claim.setdefault(n, min(t))
    r = Retail(opt("--retail", j("orig", "default.xbe")), starts); more = lengths(r.size, starts, csv.DictReader(open(j("config", "matched.csv"))), r.read)
    if more: r = Retail(opt("--retail", j("orig", "default.xbe")), {**starts, **more})
    print(f"borders retail's exception records state: {r.stated}; matching functions without a start here, taken with their length from config/matched.csv: {len(more)} {[hex(x) for x in more]}")
    o = Ours(a[1], claim); s = Audit(r, o)
    s.match = {int(x["address"], 16) for f in ("matched.csv", "matched_fesl.csv") for x in csv.DictReader(open(j("config", f)))}; who = os.path.join(a[1], "fesl.csv"); ours_ = {int(x["address"], 16) for x in csv.DictReader(open(who)) if x["answered by"] == "src/fesl"} if os.path.exists(who) else set()      # written by link.py --fesl-mixed
    s.third = {int(x["address"], 16) for x in csv.DictReader(open(j("config", "functions.csv"))) if x["kind"] == "fesl"}; s.written = {int(x["address"], 16) for x in csv.DictReader(open(j("config", "functions.csv"))) if x["kind"] in ("game", "fesl")}
    s.fesl = {int(x["address"], 16) for x in csv.DictReader(open(j("config", "functions.csv"))) if x["kind"] == "fesl"} - ours_; s.run()      # what WE claim to be done, only to name an open function as one
    if o.missing: print(f"INCOMPLETE: {len(o.missing)} objects of the link are gone, their statics have no name: {o.missing[:3]}")
    last = None
    for k, n in sorted((x for x in s.count.items() if x[1]), key=lambda x: (str(x[0]), -x[1])):
        if k[0] != last: last = k[0]; print(f"\n{last}: {sum(v for q, v in s.count.items() if q[0] == last)}")
        print(f"  {n:8}  {', '.join(k[1:])}")
    kinds = {int(x["address"], 16): x["kind"] for x in csv.DictReader(open(j("config", "functions.csv")))}; pairs = {t for t, v in s.same} | {t for t, v in s.open}
    s.apart = sorted(f for f in s.match - s.fesl if f not in pairs); print("\nretail functions without a partner:", dict(collections.Counter(kinds.get(f, "library or not named") for f in r.size if f not in pairs)), f"; called a match by us but not in the final program: {len(s.apart)} {[hex(x) for x in s.apart[:12]]}")
    print(f"functions: {len(s.same)} pairs with the same code, {len(s.open)} open; retail lists {len(r.size)}; {len(s.home)} places on the map; places the code reads and ours has nowhere: {len(s.lost)} {[hex(x) for x in s.lost[:8]]}")
    for f, n in collections.Counter(x[0] for x in s.doubt).most_common(): print(f"doubtful: {n} {f}")
    print("\nshares: what rests on retail's evidence, on our declaration only, on an explained difference, on nothing")
    for n, unit, key in (("operands, code of the game that is the same", 4, lambda k: k[0] == "code" and k[1] == "same"), ("operands, open functions", 4, lambda k: k[0] == "code" and k[1] == "open"), ("operands, libraries", 4, lambda k: k[0] == "code" and k[1] == "library"), (".rdata", 4, lambda k: k[0] == ".rdata"), (".data", 4, lambda k: k[0] == ".data"), (".bss", 1, lambda k: k[0] == ".bss"), ("borders between objects", 0, lambda k: k[0] == "border")):
        g = collections.Counter()
        for k, v in s.count.items():
            if key(k): g[k[-1].split(":")[0]] += v
        print(f"  {n:46}" + "  ".join(f"{x} {g[x]:,}" + (f" ({g[x] * 4:,} bytes)" if unit == 4 and "op" not in n else "") for x in ("verified", "declaration", "explained", "undecided", "difference")) + f"  of {sum(g.values()):,} {'words' if unit == 4 else 'bytes' if unit else ''}")
    p = opt("--list", None)
    if p:
        with open(p, "w", newline="") as f: w = csv.writer(f); w.writerow(["class", "kind", "retail", "ours", "what"]); w.writerows((c, k, hex(t), hex(v), x) for c, l in (("FAULT", s.faults), ("library", s.other), ("open", s.known), ("doubt", s.doubt)) for k, t, v, x in l); w.writerows(("bare", "", hex(a), "", f"{n} bytes, {z} words not 0: {w}") for a, n, z, w in s.bare)
    if s.oddly: print(f"addresses in data that begin at no aligned word: {len(s.oddly)}; shown to lead to the same place {sum(x[4] for x in s.oddly)}; retail has no address there, compared as bytes: {[hex(x[0]) for x in s.oddly if not x[4] and not r.section(x[2])]}")
    turned, used = turns(s.turned, known()); s.faults += turned
    if o.twofold: print(f"INCOMPLETE: names of statics that fit more than one place of their file: {o.twofold}")
    if s.unfound: print(f"INCOMPLETE: lists of start or exit functions that were not found in this program: {[tuple(map(hex, x)) for x in sorted(s.unfound)]}")
    if used: print(f"start functions at another turn than in retail, each place on the list with its reason: {len(used)}")
    print(f"in functions we do not call matching: {len(s.known)}", dict(collections.Counter(x[0] for x in s.known)))
    print(f"in the libraries of the SDK, other version: {len(s.other)}", dict(collections.Counter(x[0] for x in s.other)))
    print(f"\nFAULTS: {len(s.faults)}", dict(collections.Counter(x[0] for x in s.faults)))
    for k, t, v, x in s.faults[:None if "--all" in a else 60]: print(f"  {k}: retail {t:#x}, ours {v:#x}: {x}")
    kinds = {int(x["address"], 16): x["kind"] for x in csv.DictReader(open(j("config", "functions.csv")))}
    def state(a): f = r.owner(a); return "" if kinds.get(f) not in ("game", "fesl") else "match" if f in s.match else "open"
    new, gone = weigh(s.undecided(), known(), s.gaps, ends(), state); gone = {k: n for k, n in gone.items() if k not in used}; u = opt("--undecided", None)
    if u: save(u, s.undecided())
    print(f"\nUNDECIDED: {sum(s.undecided().values())} at {len(s.undecided())} places; at places on the list with a reason {sum(s.undecided().values()) - sum(new.values())}; NOT on the list {sum(new.values())} at {len(new)} places")
    for l, what in ((new, "NOT on the list, or more than it has"), (gone, "on the list and not there any more, take it out")):
        for k, n in collections.Counter(x[1] for x in l).most_common():
            z = sorted(x for x in l if x[1] == k); print(f"  {what}: {k}: {n} places, {sum(l[x] for x in z)}")
            for t, _, o_ in z[:None if "--all" in a else 60]: print(f"    {t:#x}: {l[t, k, o_]}{', ours ' + o_ if o_ else ''}")
    hidden = collections.Counter()
    for (t, k, _), n in s.undecided().items():
        if k.startswith(("code: ", "function that does not match")) and state(t) == "open": hidden[r.owner(t)] += n
    if s.here: print(f"NOT RUN HERE, but by the original: ___security_init_cookie ({s.cookie[0]:#x}): no code with /GS in this build ({len(s.here)} start function)")
    print(f"NOT SHOWN: {sum(hidden.values())} places in {len(hidden)} functions that do not match: {' '.join(hex(f) for f in sorted(hidden))}")
    import verdict; return verdict.close(len(s.faults), len(o.missing) + len(s.unfound) + len(o.twofold) + sum(new.values()))

if __name__ == "__main__":
    if len(sys.argv) > 1: sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import slots; slots.heavy(); slots.take("check")
    sys.exit(main())
