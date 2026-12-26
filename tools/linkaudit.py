"""Compare the FINISHED program (default.xbe with the linker's game.map and game.exe) with the retail file, place by place.

Exit code 1: at least one FAULT, a difference that nothing explains, or INCOMPLETE. Exit code 0: no fault. These are printed, are for a person to read, and do NOT change the exit code:
differences in the libraries of the SDK (retail has later versions of some), differences in functions that do not match, places called "doubtful", and what rests "on our declaration only".
So 0 does not mean that nothing differs, and it says nothing about equal behaviour. docs/VERIFICATION.md has the limits.

usage: python tools/linkaudit.py DIR [--retail FILE] [--list FILE] [--all]      DIR: where tools/link.py wrote; --list: every finding as csv, inside build/ (it holds values of the original)

It shares NOTHING with the maker of the data (tools/gendata.py, tools/link.py, config/data_pointers.csv, words.csv are not read, no declared type is asked for).
From our side: the image, the map, the relocation table of game.exe (which words of ours are addresses) and the symbols of the objects (statics are not in the map).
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
            if m and m[1] != x[2] + s.move: sys.exit("INCOMPLETE: sections moved by different distances")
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
        s.places = sorted(s.sym); s.lib = {v for (f, n), v in s.obj.items() if ":" in f or f.startswith("<")} - {v for (f, n), v in s.obj.items() if ":" not in f and not f.startswith("<")}
        s.functions = [p for p in s.places if (s.img.section(p) or [0] * 6)[5] & 4]
    def retail(s, n):
        n = n.lstrip("_")
        if n.startswith("$"): return None                                            # made by the compiler, the same name in every object
        if n in s.claim: return s.claim[n]
        m = AUTO.match(n) or AUTO.match(n.split("$S")[0]); return int(m[1], 16) if m else None
    def statics(s, folder):
        """a section of an object lies where one of its public symbols, or an address in a function that is placed, says; then its statics have a place too"""
        paths = [l.strip().strip('"') for l in open(os.path.join(folder, "link.rsp")) if l.strip().endswith('.obj"')]
        for p in paths:
            b = re.split(r"[\\/]", p)[-1]; q = next((x for x in (os.path.join(folder, b), p) if os.path.exists(x)), None)
            if not q: s.missing.append(b); continue
            secs, sy, rel, raw = coff(q); at = {}; todo = []
            for i, (n, v, sc, t, c) in sy.items():
                if sc > 0 and c in (2, 3) and (b, n) in s.obj and (c == 2 or t == 32): at.setdefault(sc, collections.Counter())[s.obj[b, n] - v] += 1
            at = {k: c.most_common(1)[0][0] for k, c in at.items() if len(c) == 1}; todo = list(at)
            while todo:
                k = todo.pop(); h = secs[k - 1]
                for o, i, t in rel[k - 1]:
                    n, v, sc, _, c = sy[i]
                    if t != 6 or sc <= 0 or sc in at: continue
                    x = s.img.u32(at[k] + o)
                    if x is not None and h[4]: at[sc] = x - v - struct.unpack_from("<I", raw, h[4] + o)[0]; todo.append(sc)
            for n, v, sc, t, c in sy.values():
                if sc in at and c == 3 and not n.startswith((".", "$")) and n not in s.sym[at[sc] + v]: s.sym[at[sc] + v].append(n)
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
        if k[0] == "arg": s.args[k[1]].add((what[0], (what[1] + off) if what[0] == "read" and off is not None else 0 if what[0] == "read" else what[1]))
        else: s.sites[k].add((what[0], (what[1] + (off or 0)) if what[0] == "read" else what[1]))
    def walk(s, f):
        r = s.r; regs = {}; slots = {}; depth = 0; wait = {}; idx = {}; steps = {}; live = True; frame = None; lost = False
        for i in r.code(f):
            a = i.address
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
                    for k, v in given.items(): s.mark(v, ("pass", (g, k, v[1])))
                    s.calls.append((a, g, given))
                for x in ("eax", "ecx", "edx"): regs.pop(x, None); idx.pop(x, None)
                depth -= n or 0
                if n is None: slots = {}; lost = True                                # called through a pointer: how much it takes from the stack is not known
            elif m.startswith("rep") and ("movs" in m or "stos" in m):
                s.fills = True; w = 4 if m.endswith("d") else 2 if m.endswith("w") else 1; c = regs.get("ecx")
                for x in ("edi",) + (("esi",) if "movs" in m else ()):
                    if x in regs:
                        s.mark(regs[x], ("read", 0))
                        if c and c[0][0] == "const" and c[1] is not None: s.mark(regs[x], ("read", (c[0][2] + c[1]) * w))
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
        super().__init__(path); s.size = starts = dict(starts); text = next(x for x in s.sections if x[0] == ".text"); s.gaps = 0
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
        """{what: value} of a value, followed into the functions it is handed to; "read" gives the largest offset read"""
        out = {}
        for w, x in marks:
            if w == "read": out["read"] = max(out.get("read", 0), x)
            elif w == "pass":
                g, k, off = x
                if deep and (g, k) not in seen and g in s.size:
                    for a, b in s.fate(s.use(g).args.get(k, ()), deep - 1, seen | {(g, k)}).items():
                        if a == "read": out["read"] = max(out.get("read", 0), b + (off or 0))
                        elif a == "sized": continue
                        else: out.setdefault(a, b)
            else: out.setdefault(w, x)
        return out
    def text(s, a):
        b = s.read(a, 4096); n = b.find(b"\0"); return n + 1 if n > 0 and all(c in (9, 10, 13) or 32 <= c < 256 and c != 127 for c in b[:n]) else 0

class Audit:
    def __init__(s, retail, ours):
        s.r, s.o = retail, ours; s.pair = collections.defaultdict(dict); s.back = collections.defaultdict(set); s.claimed = collections.defaultdict(set); s.sites = []; s.faults = []; s.other = []; s.known = []; s.match = set(); s.fesl = set(); s.ends = []; s.home = {}; s.alikes = {}; s.users = collections.defaultdict(set); s.ender = None; s.skip = []; s.late = []; s.count = collections.Counter(); s.open = {}; s.same = {}; s.doubt = []; s.called = set(); s.through = set(); s.direct = set()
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
            done.add((t, v)); rows, same = s.walk(t, v)
            if not same and v in o.named and t not in o.named[v]: continue           # another function: one_map says so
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
            for (t, v), rows in group.items():
                lib = s.library(v); w = "library" if lib else "open" if weak else "same"
                at = {}
                for i in r.code(t):
                    for off, kind, x in fields(i): s.owner[i.address + off] = i.address; at[i.address + off] = i
                for a, b, kind, x, y, isaddr in rows:
                    c["operands", w] += 1
                    if y is None: c["code", w, "undecided: line without a partner"] += 1; continue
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
                        if weak: c["code", w, "undecided: other number in an open function"] += 1; image and s.like(x) and s.doubt.append(("open function, other value", a, b, f"{x:#x} ours {y:#x}"))
                        else: s.fault("number differs", a, b, f"{x:#x} ours {y:#x}"); c["code", w, "difference"] += 1
                        continue
                    if not image or x < 0x12000: c["code", w, "verified: same number, no place of the program"] += 1; continue
                    if kind == "abs": s.fault("number for an address", a, b, f"{x:#x} is used as a place, ours keeps the number"); c["code", w, "difference"] += 1; continue
                    k, why = s.kind_of(t, a, x) if kind == "imm" else ("", "")
                    if k == "pointer": s.fault("number for an address", a, b, f"{x:#x} is {why}, ours keeps the number"); c["code", w, "difference"] += 1
                    elif k == "number": c["code", w, "verified: same number, calculated with"] += 1
                    elif s.like(x) and (kind == "imm" or r.data(x)): c["code", w, "undecided: same number, but " + s.like(x)] += 1; s.doubt.append(("number that could be an address", a, b, f"{x:#x} {s.like(x)} {why}"))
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
        s.beside = []
        for x, y, a, b, weak, t, kind in s.late:
            have = set(s.pair.get(x, ())) | {v for v in s.at_name.get(x, ())}
            if y in have or not have and x in s.expected(y) or not have and kind == "idx" and (x in s.expected(y) or not s.expected(y)): s.add(x, y, (a, b), weak)
            else: s.beside.append((x, y, a, b, weak, kind, own[t]))
    def beside_(s):
        T = s.anchor; r = s.r
        for x, y, a, b, weak, kind, own in s.beside:
            k = bisect.bisect_left(T, x); near = [t for t in T[max(0, k - 40):k + 40] if t != x and abs(t - x) <= 256] + [t for t, v in own if t != x and s.home.get(t) == v]
            if any(s.home[t] - t == y - x for t in near): s.count["map", "end of a run: same distance as its object" if kind == "imm" else "index from outside: same distance as its object"] += 1
            elif weak: s.doubt.append(("open function names another place", a, b, f"retail {x:#x}, ours {s.o.label(y)}"))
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
    def one_map(s):
        r, o = s.r, s.o; c = s.count
        for x, y, a, b, weak, start in s.ends:                                       # the end of a run belongs to the object it runs over, not to the next one
            h = s.home.get(start)
            if h is None or y - h == x - start or weak: c["map", "end of a run: same distance from its start" if h is not None else "end of a run: start without a partner"] += 1
            else: s.fault("another object or offset", a, b, f"the run from {start:#x} ends at {x:#x}, ours after {y - h:#x} instead of {x - start:#x} bytes")
        for t, vs in sorted(s.pair.items()):
            if not r.section(t): continue
            h = s.home[t]; code = t not in r.size or not r.data(t)
            for v, q in vs.items():
                hard = [x for x, w in q if not w]; site, mine = (hard or [q[0][0]])[0]
                names = o.named.get(v); isfun = o.img.section(v) and r.name(t) not in (".data", ".rdata")
                if v != h:
                    if isfun and s.twin(t, v) or not isfun and s.constant(t, v): c["map", "explained: a second copy with the same contents"] += 1; continue
                    if hard: s.fault("two homes", site, mine, f"retail {t:#x} is {v:#x} {o.label(v)} here and {h:#x} {o.label(h)} elsewhere")
                    else: s.doubt.append(("open function names another place", site, mine, f"retail {t:#x}, elsewhere {h:#x} {o.label(h)}"))
                    continue
                w = s.expected(v)
                if not w and isfun and hard and t in r.size and (t, v) not in s.same and t in s.match: s.fault("another object or offset", site, mine, f"retail {t:#x}, ours {o.label(v)} has other code"); continue
                if t in w: c["map", "verified: the place agrees with the name"] += 1; continue
                if not w:
                    once = r.name(t) == ".data" and t >= r.d1 and sum(map(len, vs.values())) == 1
                    c["map", "declaration: a place of .bss without a name, seen once" if once else "verified: no name, but contents, code or a second sight agree"] += 1; continue
                if isfun and ((t, v) in s.same or any(s.equal_code(t, x) for x in w)): c["map", "explained: folded functions"] += 1; continue
                if not isfun and s.constant(t, v): c["map", "explained: a second copy with the same contents"] += 1; continue
                if not hard: s.doubt.append(("open function names another place", site, mine, f"retail {t:#x}, ours is {o.label(v)}")); continue
                s.fault("another object or offset", site, mine, f"retail {t:#x}, ours {v:#x} is {o.label(v)} = {', '.join(hex(x) for x in sorted(w))}")
    def expected(s, v):
        """retail places that our symbols say stand at v"""
        o = s.o
        if v in o.named: return o.named[v]
        k = bisect.bisect_right(o.places, v) - 1
        if k < 0 or o.places[k] not in o.named or o.img.section(o.places[k]) != o.img.section(v): return set()
        p = o.places[k]; return {t + v - p for t in o.named[p]} if o.img.name(p) != ".text" else set()
    def soft(s, t): q = s.pair.get(t); return bool(q) and t not in s.claimed and all(w for l in q.values() for _, w in l)      # seen in aligned lines of open functions only
    def twin(s, t, v): return any(s.equal_code(t, x) for x in s.o.named.get(v, ())) or bool(s.back[v] - {t}) and any(s.equal_code(t, x) for x in s.back[v] - {t}) or (t, v) in s.same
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
        r, o = s.r, s.o; s.at_name = collections.defaultdict(set)
        for v, ts in o.named.items():
            for t in ts: s.at_name[t].add(v)
        s.outside(); s.lists(); skip = {p for a, b in s.skip for p in range(a, b, 4)}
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
                        if r.section(w) and w in r.size and (w, u) not in s.same and (w, u) not in s.open and o.img.section(u):
                            rows, same = s.walk(w, u); (s.same if same else s.open)[w, u] = rows
            if not new: break
    def lists(s):
        """lists of functions run in order (the start and the end of the program): two places named by one function with nothing but functions and zeros between them. Compared as an order, not word by word: an entry too few would move all others"""
        r, o = s.r, s.o; s.skip = []; done = set(); c = s.count
        for (t, v), rows in sorted(s.same.items()):
            z = sorted({(x, y) for p, q, kind, x, y, isaddr in rows if kind == "imm" and isaddr and r.data(x)})
            for x in zip(z, z[1:]):
                if x[0][0] in done or not 0 < x[1][0] - x[0][0] <= 4096: continue
                a, b = x[0][0], x[1][0]; w = [r.u32(p) for p in range(a, b, 4)]
                if a % 4 or not any(w) or any(q and not (r.section(q) or [0] * 6)[5] & 4 for q in w) or 5 * sum(q in r.size for q in w if q) < 4 * sum(map(bool, w)): continue
                va, vb = x[0][1], x[1][1]; done.add(a); s.skip += [(a, b)]; A = [(p, r.u32(p)) for p in range(a, b, 4) if r.u32(p)]; B = [(p, o.img.u32(p)) for p in range(va, vb, 4) if o.img.u32(p)]; best = {}
                for i in range(len(A), -1, -1):
                    for k in range(len(B), -1, -1):
                        if i == len(A) or k == len(B): best[i, k] = 0
                        else: best[i, k] = max(best[i + 1, k], best[i, k + 1], 1 + best[i + 1, k + 1] if s.alike(A[i][1], B[k][1]) else 0)
                i = k = 0
                while i < len(A) or k < len(B):
                    if i < len(A) and k < len(B) and s.alike(A[i][1], B[k][1]) and best[i, k] == 1 + best[i + 1, k + 1]: B[k][0] in o.rel and s.keep(A[i][1], B[k][1], (A[i][0], B[k][0])); c["start and end", "verified: the same function at the same turn"] += 1; i += 1; k += 1
                    elif i < len(A) and k < len(B) and s.library(B[k][1]) and best[i + 1, k + 1] == best[i, k] and A[i][1] not in s.match: c["start and end", "explained: library, other version"] += 1; i += 1; k += 1
                    elif k == len(B) or i < len(A) and best[i + 1, k] >= best[i, k + 1]:
                        why = s.useless(A[i][1]); c["start and end", "explained: only for " + why if why else "difference"] += 1
                        if not why: s.faults.append(("not run at the start or end", A[i][0], va, f"retail {A[i][1]:#x} of the list {a:#x} has no partner at its turn"))
                        i += 1
                    else: c["start and end", "difference"] += 1; (s.other if s.library(B[k][1]) else s.faults).append(("not run at the start or end", a, B[k][0], f"ours runs {o.label(B[k][1])} at another turn than retail or alone")); k += 1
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
        """does everything it prepares belong to functions of retail that ours has not?"""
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
        if mine and not readers or readers and not readers & own: return "functions that ours has not"
        if readers and readers & own and all(s.library(v) for t, v in list(s.same) + list(s.open) if t in readers): return "functions that ours has not and the C library"
        return "functions that ours has not" if calls & s.fesl else ""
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
            a, b = r.read(t, n), o.img.read(v, n); lib = s.library(v); k = -t % 4
            if a[:k] != b[:k]: s.fault("byte differs", t, v, o.label(v))
            if n > k and a[k + (n - k) // 4 * 4:] != b[k + (n - k) // 4 * 4:]: s.fault("byte differs", t + n - 1, v + n - 1, o.label(v))
            last = max((p for p in range(t + k, t + n - 3, 4) if any(b[p - t:p - t + 4])), default=0)      # behind the last word that is not 0 in ours our object may simply end
            for p in range(t + k, t + n - 3, 4):
                q = v + p - t; w = r.u32(p); u = o.img.u32(q); x = r.section(w); say = lambda y: (c.update([(sec, y)]), kinds[sec, t].add(y.split(":")[0]))
                if any(x <= p < y for x, y in s.skip): say("verified: a list of functions, compared as an order"); continue
                if lib and (w != u or q in o.rel): say("explained: inside a library" if q in o.rel or not x else "explained: library, other version"); continue
                if q in o.rel:
                    if not x: s.fault("address for a number", p, q, f"retail {w:#x}, ours an address {o.label(u)}"); say("difference")
                    else: l = "start of a function" if w in s.starts else s.like(w); say("verified: address, " + (l or "of a place nothing else shows") if l else "declaration: address, nothing else shows a start there"); l or s.doubt.append(("address in data, only by our declaration", p, q, f"{w:#x}"))
                elif w != u:
                    what = f"retail {w:#x}{' = ' + s.like(w) if x and s.like(w) else ''}, ours {u:#x}, in {o.label(q)}"
                    if s.soft(t): say("undecided: seen in open functions only"); s.doubt.append(("open function names another place", p, q, what))
                    elif u or p < last or reached[sec][p - lo]: s.fault("value differs" if u else "entry missing", p, q, what); say("difference")
                    else: say("declaration: ours ends before this value, nothing in retail is seen to reach it"); s.doubt.append(("retail value behind the end of our object", p, q, what))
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
                    w = "explained: only named by retail functions that are not in ours (FESL, unused libraries)" if fs and not fs & paired else "undecided: without a partner, named by functions that ours has" if fs else "undecided: without a partner, named by no code"
                    c[sec, w + ", not 0"] += n; c[sec, w + ", 0"] += len(z) // 4 - n
                    if n: s.bare.append((a, len(z), n, w))
                if b > end: c[".bss", "undecided: bytes without a partner"] += b - max(a, end)
        for (sec, t), k in kinds.items(): c["objects", sec, next(x for x in ("difference", "undecided", "declaration", "explained", "verified") if x in k)] += 1
        # a place retail's code or data names and ours has nowhere
        s.lost = sorted(x for x in s.direct if r.data(x) and x not in s.home and not covered[r.name(x)][x - r.lo[r.name(x)][0]]) if s.direct else []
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
            if i == len(T) or T[i] != a: c["extent", "undecided: its start has no partner"] += 1; continue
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
    def run(s):
        s.lens = {}; s.header(); s.code(); s.other_code(); s.evidence(); s.operands(); s.data(); s.one_map(); s.beside_(); s.extents(); s.words(); s.borders(); return s

def label(o, v):
    k = bisect.bisect_right(o.places, v) - 1
    if k < 0: return "?"
    p = o.places[k]; n = o.sym[p][0]; return n if p == v else f"{n}+{v - p:#x}"
Ours.label = label

def inside(path):
    """the path, or the end of the program when it does not lie inside build/ (links are followed): what is written there holds contents of the user's executable"""
    real = lambda p: os.path.normcase(os.path.realpath(p))
    if not real(path).startswith(real(j("build")) + os.sep): sys.exit(f"refused, not inside build/: {path}")
    return path

def main():
    a = sys.argv; opt = lambda n, d: a[a.index(n) + 1] if n in a else d
    if len(a) < 2: print(__doc__); return 2
    if opt("--list", None): inside(opt("--list", None))
    starts = {}; more = j("config", "functions.csv")                         # where the functions of the retail file start, and their sizes
    if not os.path.exists(more): sys.exit("INCOMPLETE: config/functions.csv is missing")
    for x in csv.DictReader(open(more)): x["size"] and x["kind"] != "part" and starts.__setitem__(int(x["address"], 16), int(x["size"]))      # a part lies inside another function
    claim = names(); lib = collections.defaultdict(set)
    for l in open(j("build", "lib_symbols.txt")):
        q = l.split()
        if "CONFLICT" not in l: lib[q[1].lstrip("_")].add(int(q[0], 16))
    for n, t in lib.items():
        if len(t) == 1 and not n.startswith("$"): claim.setdefault(n, min(t))
    r = Retail(opt("--retail", j("orig", "default.xbe")), starts); o = Ours(a[1], claim); s = Audit(r, o)
    s.match = {int(x["address"], 16) for x in csv.DictReader(open(j("config", "matched.csv")))}; s.fesl = {int(x["address"], 16) for x in csv.DictReader(open(j("config", "functions.csv"))) if x["kind"] == "fesl"}; s.run()      # what WE claim to be done, only to name an open function as one
    if o.missing: print(f"INCOMPLETE: {len(o.missing)} objects of the link are gone, their statics have no name: {o.missing[:3]}")
    last = None
    for k, n in sorted((x for x in s.count.items() if x[1]), key=lambda x: (str(x[0]), -x[1])):
        if k[0] != last: last = k[0]; print(f"\n{last}: {sum(v for q, v in s.count.items() if q[0] == last)}")
        print(f"  {n:8}  {', '.join(k[1:])}")
    kinds = {int(x["address"], 16): x["kind"] for x in csv.DictReader(open(j("config", "functions.csv")))}; pairs = {t for t, v in s.same} | {t for t, v in s.open}
    s.apart = sorted(f for f in s.match if f not in pairs); print("\nretail functions without a partner:", dict(collections.Counter(kinds.get(f, "library or not named") for f in r.size if f not in pairs)), f"; called a match by us but not in the final program: {len(s.apart)} {[hex(x) for x in s.apart[:12]]}")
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
    print(f"in functions we do not call matching: {len(s.known)}", dict(collections.Counter(x[0] for x in s.known)))
    print(f"in the libraries of the SDK, other version: {len(s.other)}", dict(collections.Counter(x[0] for x in s.other)))
    print(f"\nFAULTS: {len(s.faults)}", dict(collections.Counter(x[0] for x in s.faults)))
    for k, t, v, x in s.faults[:None if "--all" in a else 60]: print(f"  {k}: retail {t:#x}, ours {v:#x}: {x}")
    print(f"exit code: {1 if s.faults or o.missing else 0}. It follows from FAULTS and INCOMPLETE only. Listed above and not part of it: {len(s.other)} in the libraries, {len(s.known)} in functions that do not match, {len(s.doubt)} doubtful")
    return 1 if s.faults or o.missing else 0

if __name__ == "__main__":
    if len(sys.argv) > 1: sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import slots; slots.take("check")
    sys.exit(main())
