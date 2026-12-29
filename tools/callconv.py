"""What the original's code says about a function's arguments and result, to settle conflicting declarations.

usage: .venv/Scripts/python.exe -I tools/callconv.py 0x79D60 ...     evidence for single functions
       .venv/Scripts/python.exe -I tools/callconv.py --tree          compare every declaration in src/ with it

From the function: stack arguments it reads (float or int), registers it reads before writing them, bytes popped by ret.
From its direct callers: arguments pushed just before the call, stack cleaned after it, whether eax or st(0) is used afterwards.
Pushes are counted inside one basic block, so a caller that branches while pushing gives too low a count: evidence, not proof.
[ebp+N] is an argument only while ebp holds the frame on every path that gets there; stack that a direct callee cleans itself (ret N) is given back.
Whose code it is comes from sizes(): every known function. A place that holds the bytes of a call but lies in no known function is no caller and no "no caller" either: it is named as NOT READABLE.
Found are call and jmp with a distance of 32 bits. A function reached only by its address (a table, a pushed address) has no direct caller: "0 direct callers" says no more than that.
Not known: what an indirect call cleans (methods through a table), so arguments read through esp behind one can be missed or numbered wrongly.
Codes of --tree: RESULT  declared void everywhere, or in the definition, but a caller uses the result
                 FLOATARG  declared int, read with a float instruction only (or the reverse)
                 MOREARGS  reads more stack arguments than the definition declares
"""
import bisect, collections, csv, hashlib, itertools, json, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check as C
import codemap
import capstone
from capstone import x86 as X
TEXT = (0x12000, 0x3D337C); PROBE = 0x3C9D90                             # __alloca_probe: takes the size of a frame over 4 KB in eax and moves esp down by it
FLOATS = ("movss", "fld", "fadd", "fsub", "fmul", "fdiv", "fcom", "addss", "subss", "mulss", "divss", "comiss", "ucomiss", "cvttss2si", "cvtss2si", "fst", "rsqrtss", "sqrtss", "maxss", "minss", "fsubr", "fdivr")
INTS = {"fild", "fiadd", "fimul", "fidiv", "fisub", "cvtsi2ss", "fist", "fistp"}
isfloat = lambda m: m.startswith(FLOATS) and m not in INTS

def sizes(read, exported=None):
    """{address: size of its code} of every known function: config/functions.csv has them all"""
    return dict(C.original_sizes() if exported is None else exported)

class Original:
    def __init__(self):
        self.read = C.load_xbe(); self.sizes = sizes(self.read); self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); self.md.detail = True; self.calls = collections.defaultdict(list); self.starts = sorted(self.sizes); self.ins = {}; self.known = {}
        self.text = self.read(TEXT[0], TEXT[1] - TEXT[0])
        for p in range(len(self.text) - 5):
            if self.text[p] in (0xE8, 0xE9):
                t = (TEXT[0] + p + 5 + struct.unpack_from("<i", self.text, p + 1)[0]) & 0xFFFFFFFF
                if TEXT[0] <= t < TEXT[1]: self.calls[t].append(TEXT[0] + p)
    def body(self, a, size=None):
        if a not in self.ins: self.ins[a] = list(codemap.disasm(self.md, self.read(a, size or self.sizes.get(a) or 0x200), a))
        return self.ins[a]
    def owner(self, p):
        i = bisect.bisect_right(self.starts, p) - 1; return self.starts[i] if i >= 0 and p < self.starts[i] + self.sizes[self.starts[i]] else None

    def cleans(self, t):
        """bytes that a function takes off the stack itself"""
        return max((i.operands[0].imm for i in self.body(t) if i.mnemonic.startswith("ret") and i.operands), default=0) if t in self.sizes else 0

    def reads(self, a, size=None):
        """({argument index: set of 'float' 'int'}, registers read before written, bytes popped). Depth is followed along the straight code and jumps."""
        ins = {i.address: i for i in self.body(a, size)}; args = collections.defaultdict(set); regs = set(); pop = None; seen = set(); todo = [(a, 0, None, frozenset())]; framed = collections.defaultdict(set)
        while todo:
            p, depth, frame, written = todo.pop()
            while p in ins and (p, depth, frame) not in seen and len(seen) < 12000:
                seen.add((p, depth, frame)); i = ins[p]; m = i.mnemonic; ops = i.operands; r, w = i.regs_access(); r = {i.reg_name(x) for x in r}; w = {i.reg_name(x) for x in w}
                same = m in ("xor", "sub", "sbb") and len(ops) == 2 and ops[0].type == ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg
                for full, parts in (("eax", "eax ax al ah"), ("ecx", "ecx cx cl ch"), ("edx", "edx dx dl dh")) if m not in ("push", "call") or m == "call" and ops[0].type != X.X86_OP_IMM else ():
                    if full not in written and not same and r & set(parts.split()) - written: regs.add(full)      # written holds ah, ch, dh by themselves (lahf): only that byte is no argument then
                for o in ops:
                    if o.type == X.X86_OP_MEM and not o.mem.index and m != "lea":
                        b = i.reg_name(o.mem.base) if o.mem.base else ""; off = o.mem.disp - depth - 4 if b == "esp" else -1; kind = "float" if isfloat(m) else "any" if m in ("push", "mov") else "int"
                        if off >= 0 and o.access & 1: args[off // 4].add(kind)
                        if b == "ebp" and o.access & 1: framed[p, o.mem.disp, kind].add(frame)            # an argument only if ebp is the frame on every path
                    elif o.type == X.X86_OP_MEM and m == "lea" and o.mem.base and i.reg_name(o.mem.base) == "esp" and o.mem.disp - depth - 4 >= 0: args[(o.mem.disp - depth - 4) // 4].add("address")
                written = written | {f for f in ("eax", "ecx", "edx") if any(x in w for x in (f, f[1:], f[1] + "l"))} | w & {"ah", "ch", "dh"}
                if m == "push": depth += 4
                elif m == "pop": depth -= 4
                elif m in ("sub", "add") and ops[0].type == X.X86_OP_REG and i.reg_name(ops[0].reg) == "esp" and ops[1].type == X.X86_OP_IMM: depth += ops[1].imm if m == "sub" else -ops[1].imm
                elif m == "leave" and frame is not None: depth = frame - 4
                elif m == "mov" and len(ops) == 2 and ops[0].type == ops[1].type == X.X86_OP_REG and i.reg_name(ops[0].reg) == "esp" and i.reg_name(ops[1].reg) == "ebp" and frame is not None: depth = frame
                elif m == "call" and ops[0].type == X.X86_OP_IMM and ops[0].imm == PROBE:
                    size = ins.get(p - 5); written = written | {"eax"}                                    # the compiler sets eax right before the call
                    if size and size.mnemonic == "mov" and size.operands[1].type == X.X86_OP_IMM and size.reg_name(size.operands[0].reg) == "eax": depth += size.operands[1].imm
                    else: break                                                                           # depth unknown from here: say nothing
                elif m == "call": written = written | {"eax", "ecx", "edx"}; depth -= self.cleans(ops[0].imm) if ops[0].type == X.X86_OP_IMM else 0
                if m == "mov" and len(ops) == 2 and ops[0].type == ops[1].type == X.X86_OP_REG and i.reg_name(ops[0].reg) == "ebp" and i.reg_name(ops[1].reg) == "esp": frame = depth
                elif w & {"ebp", "bp"}: frame = None                                                       # from here ebp is an ordinary register
                if m.startswith("ret"): pop = ops[0].imm if ops else 0; break
                if m == "jmp":
                    if ops[0].type != X.X86_OP_IMM: break
                    p = ops[0].imm; continue
                if m.startswith("j") and ops and ops[0].type == X.X86_OP_IMM: todo.append((ops[0].imm, depth, frame, written))
                p += i.size
        for (p, disp, kind), frames in framed.items():
            if None not in frames:
                for f in frames:
                    if disp - f - 4 >= 0: args[(disp - f - 4) // 4].add(kind)
        return dict(args), regs, pop

    def unread(self, a):
        """places that hold the bytes of a call of a or a jump to it and lie in no known function, or behind the point where its code could be read: each may be a caller that callers() does not show, or chance"""
        out = []
        for p in self.calls.get(a, ()):
            f = self.owner(p)
            if f is None: out.append(p); continue
            ins = self.body(f)
            if not ins or ins[-1].address + ins[-1].size < min(p + 5, f + self.sizes[f]) and p >= ins[-1].address + ins[-1].size: out.append(p)
        return out

    def callers(self, a):
        """[(address, pushes in the block, bytes cleaned right after, use of the result)]. What could not be looked at is not in it: unread()"""
        out = []
        for p in self.calls.get(a, ()):
            f = self.owner(p)
            if f is None: continue
            ins = self.body(f); index, targets = self.known.get(f) or self.known.setdefault(f, ({i.address: k for k, i in enumerate(ins)}, {i.operands[0].imm for i in ins if i.mnemonic.startswith("j") and i.operands and i.operands[0].type == X.X86_OP_IMM})); k = index.get(p)
            if k is None or ins[k].mnemonic != "call": out.append((p, None, None, "tail jump")) if k is not None else None; continue
            n = 0; q = k - 1
            while q >= 0 and ins[q].mnemonic != "call" and not ins[q].mnemonic.startswith(("j", "ret")):
                m = ins[q]
                if m.mnemonic == "push": n += 1
                if m.mnemonic == "add" and m.op_str.startswith("esp,") or m.mnemonic == "pop": break
                if m.mnemonic == "sub" and m.op_str.startswith("esp,"): break
                if m.address in targets: break
                q -= 1
            clean = 0; use = "?"; wrote = False
            for m in ins[k + 1:k + 24]:
                if m.mnemonic == "add" and m.op_str.startswith("esp,") and not clean: clean = m.operands[1].imm
                r, w = m.regs_access(); r = {m.reg_name(x) for x in r}; w = {m.reg_name(x) for x in w}; same = m.mnemonic in ("xor", "sub") and len(m.operands) == 2 and m.operands[0].type == m.operands[1].type == X.X86_OP_REG and m.operands[0].reg == m.operands[1].reg or m.mnemonic == "or" and m.op_str.endswith("0xffffffff") or m.mnemonic == "and" and m.op_str.endswith(", 0")
                if m.mnemonic in ("lahf", "fnstsw"): use = "none"; break
                if m.mnemonic.startswith(("fst", "fmul", "fadd", "fcom", "fsub", "fdiv", "fchs", "fabs", "fxch")) and "?" == use: use = "float"; break
                if m.mnemonic.startswith("fld") or m.mnemonic == "fild": use = "none"; break
                if r & {"eax", "ax", "al", "ah"} and not same and not m.mnemonic.startswith(("ret", "j")): use = "eax" if m.mnemonic != "call" or m.operands[0].type != X.X86_OP_IMM else "none"; break
                if m.mnemonic.startswith("ret"): use = "returned"; break
                if w & {"eax", "ax", "al"} or m.mnemonic == "call": use = "none"; break
                if m.mnemonic.startswith("j"): break
            out.append((p, n, clean, use))
        return out

PARTS = {q: k for k, v in dict(eax="eax ax ah al", ebx="ebx bx bh bl", ecx="ecx cx ch cl", edx="edx dx dh dl", esi="esi si", edi="edi di").items() for q in v.split()}
FULL = {**PARTS, **{f"xmm{k}": f"xmm{k}" for k in range(8)}}
SAVED = {"ebx", "esi", "edi"}; RANK = ("any", "int", "float", "ptr")
def inputs(ins, start, cleans=lambda t: 0):
    """What a function takes from outside: ({register: kind}, {stack word: kind}, was all of it read), for code in any place, the original's or ours. A kind is ptr (memory is addressed
    through the value), float, int or any (only copied or handed on). The value is followed through copies between registers. Saving a register is no use of it.
    Not seen: a register that is only passed on, untouched, to a function called; push ecx is taken for the way the compiler makes room for a local.
    Not all is read when a jump goes through a table, or when there are too many paths."""
    ins = {i.address: i for i in ins}; regs = {}; words = {}; saved = {}; whole = True; written = set(); seen = set(); todo = [(start, 0, None, tuple((r, r) for r in sorted(set(FULL.values()))))]
    def use(tag, kind):
        if tag is not None: d = words if isinstance(tag, int) else regs; d[tag] = max(d.get(tag, "any"), kind, key=RANK.index)
    while todo:
        p, depth, frame, tags = todo.pop(); tags = dict(tags)
        while p in ins:
            k = (p, depth, frame, tuple(sorted(tags.items(), key=str)))
            if k in seen: break
            if len(seen) > 20000: whole = False; break
            seen.add(k); i = ins[p]; m = i.mnemonic; ops = i.operands; r, w = i.regs_access(); r = {i.reg_name(x) for x in r}; w = {i.reg_name(x) for x in w}; reg = lambda o: i.reg_name(o.reg) if o.type == X.X86_OP_REG else ""
            nop = m in ("mov", "lea") and len(ops) == 2 and ops[0].type == X.X86_OP_REG and (ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg or ops[1].type == X.X86_OP_MEM and ops[1].mem.base == ops[0].reg and not ops[1].mem.disp and (not ops[1].mem.index))
            const = m in ("xor", "sub", "sbb", "xorps", "pxor") and len(ops) == 2 and ops[0].type == ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg or m in ("or", "and") and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_IMM and ops[1].imm in ((-1, 0xFFFFFFFF) if m == "or" else (0,))
            loaded = None
            if not nop:
                for o in ops:
                    if o.type != X.X86_OP_MEM: continue
                    b = i.reg_name(o.mem.base) if o.mem.base else ""; x = i.reg_name(o.mem.index) if o.mem.index else ""
                    if b in PARTS: use(tags.get(b), "any" if m == "lea" else "int" if o.mem.disp & 0xFFFFFFFF >= TEXT[0] and o.mem.disp > 0 else "ptr")
                    if x in PARTS: use(tags.get(x), "int")
                    at = o.mem.disp - (depth if b == "esp" else frame) - 4 if not x and (b == "esp" or b == "ebp" and frame is not None) else -1
                    if at >= 0 and o.access & 1:
                        use(at // 4, "float" if isfloat(m) else "any" if m in ("push", "mov") else "int")
                        if m == "mov" and ops[0].type == X.X86_OP_REG: loaded = at // 4
                if not const:
                    for o in ops:
                        q = reg(o)
                        if q not in FULL or not o.access & 1: continue
                        f = FULL[q]
                        if m == "push" and tags.get(f) == f == "ecx": pass
                        elif m == "push" and tags.get(f) == f and f in SAVED: saved.setdefault(f, p)      # saved, or an argument for somebody: decided at the end
                        else: use(tags.get(f), "float" if f.startswith("xmm") else "any" if m in ("mov", "push") and q == f else "int")
                copy = tags.get(reg(ops[1])) if m in ("mov", "movaps", "movss") and len(ops) == 2 and ops[0].type == ops[1].type == X.X86_OP_REG else loaded
                for q in w:
                    if q in FULL: tags[FULL[q]] = copy if len(ops) and reg(ops[0]) == q else None; written.add(FULL[q])
            if m == "push": depth += 4
            elif m == "pop": depth -= 4
            elif m == "leave" and frame is not None: depth = frame - 4
            elif m in ("sub", "add") and reg(ops[0]) == "esp" and ops[1].type == X.X86_OP_IMM: depth += ops[1].imm if m == "sub" else -ops[1].imm
            elif m == "mov" and reg(ops[0]) == "esp" and reg(ops[1]) == "ebp" and frame is not None: depth = frame
            elif m == "call":
                if ops[0].type == X.X86_OP_IMM and ops[0].imm == PROBE:
                    size = ins.get(p - 5)
                    if not size or size.mnemonic != "mov" or size.operands[1].type != X.X86_OP_IMM: break
                    depth += size.operands[1].imm
                elif ops[0].type == X.X86_OP_IMM: depth -= cleans(ops[0].imm)
                for q in FULL.values():
                    if q not in SAVED: tags[q] = None
            if m == "mov" and reg(ops[0]) == "ebp" and reg(ops[1]) == "esp": frame = depth
            elif w & {"ebp", "bp"}: frame = None
            if m.startswith("ret"): break
            if m == "jmp":
                if ops[0].type != X.X86_OP_IMM: whole = False; break
                p = ops[0].imm; continue
            if m.startswith("j") and ops and ops[0].type == X.X86_OP_IMM: todo.append((ops[0].imm, depth, frame, tuple(tags.items())))
            p += i.size
    for f in saved:
        if f not in written: use(f, "any")                                # never changed here, so there was nothing to save: it is handed on
    return regs, words, whole

class Cached:
    """the same answers for whole-tree runs, kept in build/callconv.<stamp>.json for as long as everything they depend on stays the same"""
    @staticmethod
    def key(*files, more=b""): return hashlib.sha256(capstone.__version__.encode() + more + b"".join(hashlib.sha256(open(p, "rb").read()).digest() for p in files)).hexdigest()[:16]
    def __init__(self):
        Z = self.sizes = sizes(C.load_xbe())      # the answer itself is in the key
        self.stamp = self.key(C.j("orig", "default.xbe"), os.path.abspath(__file__), C.j("config", "functions.csv"), codemap.__file__, more=json.dumps(sorted(Z.items())).encode()); self.path = os.path.join(C.CACHE, f"callconv.{self.stamp}.json"); self.o = None; self.new = False
        self.d = json.load(open(self.path)) if os.path.exists(self.path) else {}
    def get(self, a):
        k = str(a)
        if k not in self.d:
            self.o = self.o or Original(); args, regs, pop = self.o.reads(a); self.new = True; self.d[k] = [{str(x): sorted(y) for x, y in args.items()}, sorted(regs), pop, self.o.callers(a), self.o.unread(a)]
        return self.d[k]
    def reads(self, a): args, regs, pop = self.get(a)[:3]; return {int(x): set(y) for x, y in args.items()}, set(regs), pop
    def callers(self, a): return [tuple(x) for x in self.get(a)[3]]
    def unread(self, a): return list(self.get(a)[4])
    def save(self):
        if self.new: t = f"{self.path}.{os.getpid()}"; json.dump(self.d, open(t, "w")); C.put(t, self.path)

def findings(fn):
    """in the analyzer's form"""
    o = Cached(); r, n = tree(o, fn); o.save(); return [dict(code=c, severity=s, where=w, text=t) for c, s, w, t in r]

def describe(o, a):
    args, regs, pop = o.reads(a); cs = o.callers(a); un = o.unread(a); a in o.sizes or print(f"{a:#x}: NOT A KNOWN FUNCTION: no size, its first 512 bytes are read"); print(f"{a:#x}: reads stack arguments { {k + 1: '/'.join(sorted(v)) for k, v in sorted(args.items())} }, registers {sorted(regs) or 'none'}, pops {pop}; {len(cs)} direct callers" + (f"; NOT READABLE: {len(un)} more places that look like a call, in no known function: " + ", ".join(map(hex, un[:8])) if un else ""))
    n = collections.Counter((p, c, u) for _, p, c, u in cs)
    for (p, c, u), x in n.most_common(12): print(f"  x{x}: {p} pushes before, {c} bytes cleaned after, result {u}: " + ", ".join(f"{y[0]:#x}" for y in cs if y[1:] == (p, c, u))[:120])

def tree(o, fn):
    """findings about declarations, from {address: [(name, signature, layouts, has body, where, typedefs)]} as analyze.tree_checks returns it"""
    import analyze as A
    out = []; done = 0; o.left = []
    for a, v in sorted(fn.items()):
        if a not in o.sizes or a in A.FOLDED: o.left.append((a, "one address for several functions" if a in A.FOLDED else "no size")); continue
        done += 1; body = [x for x in v if x[3]] or v; name, (cv, ret, ps, var), lay, isdef, where, td = body[0]; used = [c for c in o.callers(a) if c[3] in ("eax", "float")]
        kind = A.abi(ret, lay, td)
        if kind == "void" and any(c[3] == "eax" for c in used) and sum(c[3] == "eax" for c in used) * 2 >= sum(c[3] in ("eax", "none") for c in o.callers(a)):
            out.append(("RESULT", "P2", where, f"{a:#x} {name}: declared void, but {len(used)} callers use the result, first at {used[0][0]:#x}"))
        if ps is None or var or cv not in ("cdecl", "stdcall"): continue
        args, regs, pop = o.reads(a); slots = []
        for t in ps:
            s, k = A.shape(t, lay, td); slots += [k if (s or 4) == 4 else "wide"] * (((s or 4) + 3) // 4)
        if A.abi(ret, lay, td).startswith("rec") and (A.shape(ret, lay, td)[0] or 0) not in (1, 2, 4, 8): slots.insert(0, "ptr")
        extra = [k for k in args if k >= len(slots)]
        if extra and isdef: out.append(("MOREARGS", "P2", where, f"{a:#x} {name}: declares {len(slots)} argument words, but reads number {max(extra) + 1}"))
        n = max(args, default=-1) + 1                                                                        # with arguments in registers word k is not parameter k: any choice that fits will do
        if regs and n < len(slots) <= 16 and any(all(not (c[k] == "int" and v == {"float"} or c[k] == "float" and v == {"int"}) for k, v in args.items()) for c in itertools.combinations(slots, n)): continue
        for k, s in enumerate(slots):
            if k in args and s == "int" and args[k] == {"float"} or k in args and s == "float" and args[k] == {"int"}: out.append(("FLOATARG", "P2", where, f"{a:#x} {name}: argument {k + 1} is declared {s}, but read as {'/'.join(sorted(args[k]))}"))
    return out, done

if __name__ == "__main__":
    C.slots.take("check")
    o = Cached() if sys.argv[1:] == ["--tree"] else Original()
    if sys.argv[1:] == ["--tree"]:
        import analyze as A
        _, x = A.tree_checks(A.units(C.sources()), C.load_syms()); r, n = tree(o, x["functions"]); o.save(); [print(*f) for f in r]; print(f"{len(r)} findings, {n} functions compared"); [print(f"NOT COMPARED, {w}: {len(l)}: " + " ".join(map(hex, l[:20]))) for w in sorted({w for _, w in o.left}) for l in [[a for a, x in o.left if x == w]]]
    elif len(sys.argv) > 1: [describe(o, int(a, 16)) for a in sys.argv[1:]]
    else: print(__doc__); sys.exit(2)
