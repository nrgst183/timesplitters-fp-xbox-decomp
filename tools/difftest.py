"""Run our version of a function and the original's in an emulator, on the same inputs, and compare.

usage: .venv/Scripts/python.exe -I tools/difftest.py src/x/file.c function [--runs 200] [--seed 1] [--fpcw 7F] [--ints 0:64] [--record]
       .venv/Scripts/python.exe -I tools/difftest.py --case tests/cases/x.json        a captured call
       .venv/Scripts/python.exe -I tools/difftest.py --selftest
       .venv/Scripts/python.exe -I tools/difftest.py --partials           every written function that does not match

Both run inside the original's memory image, so everything they call is the original's code. Memory the image
does not hold (zero-initialised data, anything a pointer leads to) is made up as it is touched, the same for both.
Compared: the return value (as its declared type), every byte written outside the stack, the registers a callee must
keep, and the bytes popped on return. A run that ends in a kernel call, a bad jump or the instruction limit on
either side is inconclusive, unless only one side ends that way: that is a difference. Hitting the instruction, time or
memory limit is never evidence of anything. Verdicts: DIFFERENT; SAME (at least 50 conclusive runs, no limit hit, 90% of the
original's code and of ours executed in them); otherwise INCOMPLETE, with the reason. Exit codes: 0 SAME, 1 DIFFERENT, 2 INCOMPLETE.
Both sides get the same registers, the same stack and the same memory. Where the original takes arguments in registers, the kinds of the made-up values come from
what its code does with each register and stack word (callconv.inputs), else from the declaration. A static function of ours may take one argument in another register
than the original, because the compiler chooses it (so may one that it calls: then our own is called, not the original's): then both registers hold the same value on both sides, and the result says so. That is never SAME: the best
verdict is INCOMPLETE, naming the registers. A function that other files can call gets no such help: there another register is a real difference.
Every verdict says which outputs were compared, and in how many of the conclusive runs: the result (eax, edx:eax, the x87 stack or xmm0), memory, and memory behind a pointer
argument (output parameters). A result that cannot be observed is no result: when the original never puts one where the declaration says it is, the verdict is INCOMPLETE.
--ints limits integer parameters to a range (say, a length), which is then part of what was tested.
--record adds a passing function to config/equivalent.csv (at least 50 conclusive runs, 90% of the original's code executed).
"""
import csv, functools, itertools, json, os, random, re, struct, sys, time, traceback
def unexpected(kind, e, tb):
    """a failure nobody foresaw compared nothing. Python ends with 1 then, which means DIFFERENT here"""
    traceback.print_exception(kind, e, tb); print(f"INCOMPLETE: NOT PROCESSED: the tester broke off: {kind.__name__}: {e}"); sys.exit(2)
if __name__ == "__main__": sys.excepthook = unexpected                         # in front of the other imports: one that fails is such a failure too
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check as C, analyze as A, callconv as K
import capstone, codemap
import unicorn as U
from unicorn import x86_const as X
j = C.j; NEW, LIT, STACK, ARENA, STOP = 0x0E000000, 0x0E800000, 0x0F000000, 0x10000000, 0x0D000000
SPECIAL = [0, 1, 2, 3, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0x3F800000, 0xBF800000, 0x3F000000, 0x80000001, 0x00000001, 0x7F7FFFFF, 0x42C80000, 100, 255, 256, 65535]
NAMED = {n: getattr(X, "UC_X86_REG_" + n.upper()) for n in ("eax", "ebx", "ecx", "edx", "esi", "edi") + tuple(f"xmm{k}" for k in range(8))}
KEEP = (X.UC_X86_REG_EBX, X.UC_X86_REG_ESI, X.UC_X86_REG_EDI, X.UC_X86_REG_EBP)

def sections():
    d = open(j("orig", "default.xbe"), "rb").read(); u = lambda o: struct.unpack_from("<I", d, o)[0]; b = u(0x104)
    return [(va, vs, d[raw:raw + rs]) for _, va, vs, raw, rs in (struct.unpack_from("<5I", d, u(0x120) - b + i * 56) for i in range(u(0x11C)))]

def word(r):
    k = r.random()
    if k < .35: return r.randrange(0, 9)
    if k < .55: return 0
    if k < .75: return struct.unpack("<I", struct.pack("<f", r.choice((r.uniform(-2, 2), r.uniform(-500, 500), float(r.randrange(-20, 20))))))[0]
    if k < .95: return ARENA + r.randrange(0, 0x40000) * 16
    return r.choice(SPECIAL)

KINDS = ("fractions", "magnitudes", "cancellation", "thresholds")
def number(r, kind, seed, near):
    """a float of an ordinary run. word() seldom shows in which order floats are added: its small whole numbers and its pointers, read as floats, add up exactly. So: fractions of like size; the same
    over 24 powers of two; a few values of both signs that lie next to each other, so that sums nearly cancel; and the constants the function itself uses, with their neighbours"""
    if kind == "nans" and r.random() < .35: return r.choice((0x7FC00000, 0xFFC00000)) | r.randrange(1, 0x3FFFFF)      # each with bits of its own
    v = r.uniform(.5, 2)
    if kind == "magnitudes": v = r.uniform(1, 2) * 2.0 ** r.randint(-12, 12)
    elif kind == "cancellation": v = random.Random(seed * 31 + r.randrange(4)).uniform(.5, 2) * (1 + r.randint(-3, 3) * 2.0 ** -23)
    elif kind == "thresholds" and near and r.random() < .5: v = r.choice(near) * (1 + r.randint(-2, 2) * 2.0 ** -23)
    return struct.unpack("<I", struct.pack("<f", v * r.choice((1, 1, -1))))[0]
def plain(r, kind, seed, near):
    k = r.random()
    if k < .85: return number(r, kind, seed, near)                          # a sum shows its order only if all its numbers are fractions: with half of them, 4 of 21 tests of known reorderings missed it, now none
    return 0 if k < .88 else r.randrange(1, 9) if k < .92 else ARENA + r.randrange(0, 0x40000) * 16

ARITHMETIC = re.compile(r"(add|sub|mul|div|min|max|sqrt|rsqrt|rcp|u?comi|cmp\w*)(ss|sd|ps|pd)$|cvt|f(add|sub|mul|div|iadd|isub|imul|idiv|u?com|i?st|ild|sqrt|abs|chs|rnd)")
@functools.lru_cache(64)
def constants(va):
    """None if the function does not calculate with floats, else the float constants it reads"""
    o = original(); body = o.body(va); out = {1.0}
    if not any(ARITHMETIC.match(i.mnemonic) for i in body): return None
    for i in body:
        m = re.search(r"dword ptr \[(0x[0-9a-f]+)\]", i.op_str)
        if m and re.match(r"f|.*ss$", i.mnemonic):
            try: v, = struct.unpack("<f", o.read(int(m[1], 16), 4))
            except Exception: continue                                      # not in the file: a variable
            if 1e-9 < abs(v) < 1e9: out.add(abs(v))
    return tuple(sorted(out))

def build(path, name, own=()):
    """Link the whole object: named functions go to the original, inlined-helper copies and literals to memory of their own; so do the functions in own."""
    (_, rc, text, obj), = C.compile_all([os.path.abspath(path)])
    if rc: sys.exit(text)
    addr, read = C.load_syms(), C.load_xbe(); fs = list(C.functions(obj)); at = {}; pos = NEW; lits = {}; lp = LIT; mem = []
    for f in fs: at[(f[3], f[4])] = pos; pos += (len(f[1]) + 31) & ~15
    target = next((f for f in fs if f[0] == name), None)
    if not target: sys.exit(f"{name}: not in {path}")
    for n, code, rels, sec, start, content in fs:
        code = bytearray(code); here = at[(sec, start)]
        for off, (sn, sv, ss, _, _), t in rels:
            old = struct.unpack_from("<I", code, off)[0]; a = C.lookup(addr, sn.lstrip("_"))
            if ss == sec: tgt = here + sv - start
            elif a is not None and not (sn.lstrip("_") in own and (ss, sv) in at): tgt = a
            elif (ss, sv) in at: tgt = at[(ss, sv)]
            elif ss > 0:
                if ss not in lits: body = content(ss); lits[ss] = lp; mem.append((lp, bytes(body) or b"\0" * 4096)); lp += (max(len(body), 4096) + 15) & ~15
                tgt = lits[ss] + sv
            else: sys.exit(f"{n}: {sn} has no address")
            struct.pack_into("<I", code, off, (old + tgt - (here + off + 4 if t == 0x14 else 0)) & 0xFFFFFFFF)
        mem.append((here, bytes(code)))
    va = C.lookup(addr, name); body = bytes(C.link(*target, va, addr, read)[0])
    return va, at[(target[3], target[4])], mem, body

IMAGE = {}
@functools.lru_cache(4096)
def made(seed, page, ordinary=None, near=()): r = random.Random((seed << 32) ^ page); return struct.pack("<1024I", *(plain(r, ordinary, seed, near) if ordinary else word(r) for _ in range(1024)))
SSE = {}
def two_nans(start, code):
    """{address: (first register, second operand, size)} of the additions, subtractions, products and quotients of single floats. When both operands are NaN the processor keeps the FIRST, made quiet; the emulator chooses by their
    bits, whatever the order. So `a + b` against `b + a` was the same to the tester (0x73870, measured on a processor)"""
    k = start, bytes(code)
    if k not in SSE:
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True; SSE[k] = out = {}
        for i in codemap.disasm(md, k[1], start):
            if i.mnemonic not in ("addss", "subss", "mulss", "divss"): continue
            a, b = i.operands; m = b.mem if b.type == capstone.x86.X86_OP_MEM else None; reg = lambda r: getattr(X, "UC_X86_REG_" + i.reg_name(r).upper()) if r else None
            out[i.address] = reg(a.reg), (reg(m.base), reg(m.index), m.scale, m.disp) if m else reg(b.reg), i.size
    return SSE[k]
@functools.lru_cache(None)
def one_store(code):
    """is the block one instruction, and no repeated one: `rep stosd` comes back to itself for every step"""
    i = next(capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32).disasm_lite(code, 0), (0, 0, "rep")); return i[1] == len(code) and not i[2].startswith("rep")
NAN = lambda v: (v & 0x7FFFFFFF) > 0x7F800000
OWN_CODE = "made-up code changed itself"
CLOCK = 0x153891, 0x1539A9, 0x153B01, 0x3D1267, 0x3DC0D0                     # every rdtsc of the original
class Machine:
    ours_first = True                                                        # False only in tools/test_defects.py: for a test of the emulator's defect
    def nans(self, mu, at, size, op):
        a, b, size = op; first = mu.reg_read(a)
        if not NAN(first & 0xFFFFFFFF): return
        if isinstance(b, tuple):
            v = (sum(mu.reg_read(r) * s for r, s in ((b[0], 1), (b[1], b[2])) if r) + b[3]) & 0xFFFFFFFF
            if hasattr(self, "reads"): self.reads.update(range(v, v + 4))      # the instruction may be passed over, and then the emulator tells of no read: keep() would lack these bytes
            try: second = struct.unpack("<I", mu.mem_read(v, 4))[0]
            except U.UcError: self.need(v, 4); second = struct.unpack("<I", mu.mem_read(v, 4))[0]      # only what is missing: our literals and the stack are there, but not in `pages`
        else: second = mu.reg_read(b) & 0xFFFFFFFF
        if NAN(second): mu.reg_write(a, first | 0x400000); mu.reg_write(X.UC_X86_REG_EIP, at + size)
    def __init__(self, secs, extra, seed, fpcw, case=None, ordinary=None, near=()):
        self.ordinary = ordinary; self.near = near; self.mu = mu = U.Uc(U.UC_ARCH_X86, U.UC_MODE_32); self.seed = seed; self.pages = set(); self.writes = {}; self.end = None; self.seen = set(); self.block = (0, 0); self.store = None; self.lost = False; self.first = {}; self.patience = 1; self.case = case or {}
        image = {} if case else IMAGE.setdefault("", {})                 # pages the file has bytes for; other pages are made when touched
        for va, vs, raw in secs if not image else ():
            for p in range(va & ~4095, (va + len(raw) + 4095) & ~4095, 4096):
                image.setdefault(p, bytearray(4096)); lo, hi = max(p, va), min(p + 4096, va + len(raw)); image[p][lo - p:hi - p] = raw[lo - va:hi - va]
        tails = [(va + len(raw), min(va + vs, (va + len(raw) + 4095) & ~4095)) for va, vs, raw in secs if len(raw) & 4095 and vs > len(raw)]
        if self.ours_first: mu.mem_map(NEW, 0x1000000)                       # before everything else, see blocks()
        run = sorted(image); i = 0; regions = []
        while i < len(run):
            k = i
            while k + 1 < len(run) and run[k + 1] == run[k] + 4096: k += 1
            regions.append((run[i], run[k] + 4096 - run[i])); mu.mem_map(run[i], run[k] + 4096 - run[i]); mu.mem_write(run[i], b"".join(bytes(image[p]) for p in run[i:k + 1])); i = k + 1
        for a, e in tails: mu.mem_write(a, self.fill(a & ~4095)[a & 4095:][:e - a])
        self.ticks = random.Random(seed ^ 0xC10C).getrandbits(40); [mu.hook_add(U.UC_HOOK_CODE, self.clock, None, a, a) for a in CLOCK if a & ~4095 in image]
        self.pages = set(run); self.image = frozenset(run); self.top = len(run) + 600; self.ours_first or mu.mem_map(NEW, 0x1000000); mu.mem_map(STACK, 0x100000); mu.mem_map(STOP, 4096)
        for a, b in extra: mu.mem_write(a, b)
        for a, h in self.case.get("memory", []): self.need(int(a, 16), len(h) // 2); mu.mem_write(int(a, 16), bytes.fromhex(h))
        self.first = {a: bytes(mu.mem_read(a, n)) for a, n in regions} | {p: bytes(mu.mem_read(p, 4096)) for p in self.pages.difference(run)}     # what memory holds before the call
        mu.hook_add(U.UC_HOOK_MEM_READ_UNMAPPED | U.UC_HOOK_MEM_WRITE_UNMAPPED, self.missing); mu.hook_add(U.UC_HOOK_MEM_WRITE, self.wrote)
        mu.reg_write(X.UC_X86_REG_FPCW, fpcw)
    def clock(self, mu, at, size, _):
        """the processor's clock from the seed, so that both sides read the same: the real one is never the same twice, and 0x18D030 was DIFFERENT for that alone. It goes on by a step at each reading, so a reading more or less shows"""
        self.ticks += 0x2F0A1C5; mu.reg_write(X.UC_X86_REG_EAX, self.ticks & 0xFFFFFFFF); mu.reg_write(X.UC_X86_REG_EDX, self.ticks >> 32 & 0xFFFFFFFF); mu.reg_write(X.UC_X86_REG_EIP, at + size)
    def watch(self):
        """from now on, every address read"""
        self.reads = set(); self.mu.hook_add(U.UC_HOOK_MEM_READ, lambda mu, access, a, size, value, _: self.reads.update(range(a, a + size)))
    def fill(self, page): return made(self.seed, page, self.ordinary, self.near)
    def need(self, a, n):
        for p in range(a & ~4095, a + n, 4096):
            if p not in self.pages: self.mu.mem_map(p, 4096); self.mu.mem_write(p, self.fill(p)); self.pages.add(p); self.first[p] = self.fill(p)
    def missing(self, mu, access, a, size, value, _):
        if len(self.pages) > self.top: self.end = "memory limit"; return False
        self.need(a, size)
        if hasattr(self, "reads"): self.reads.update(range(a, a + size))
        return True                              # any address is as good as another: both sides see the same memory
    def wrote(self, mu, access, a, size, value, _):
        self.store = mu.reg_read(X.UC_X86_REG_EIP); self.into = a, a + size
        if not STACK <= a < STACK + 0x100000:
            if hasattr(self, "lobby_stores"): self.lobby_stores.append((self.store, a, size, value))
            for i in range(size): self.writes[a + i] = (value >> (8 * i)) & 255
    def invented(self, a):
        """is this address in a page that was made when it was touched: not in the image, not our code, not the stack"""
        return a & ~4095 in self.pages and a & ~4095 not in self.image
    def blocks(self, mu, a, size, span):
        """When the memory of our code was mapped behind smaller pieces, the emulator took a store into the k-th page mapped later for one into page k of our code. If its place in the page lay in the running block,
        it ran the store again as a block of its own (now and then an `add [x], y` added twice), and if it was unaligned it called the hooks of reads and writes no more for the rest of the run. Then an extra store of ours, or a missing one that left memory
        as it was, looked the same, and one into the memory of our own code was a false difference (0x368A10). With our code mapped first it does not happen (measured, the cause inside the emulator is not
        known). If it ever does, the run says nothing: the sign is the block that holds only the store that was just made.
        The same sign comes, rightly, when code really stores into its own running block. Made-up bytes behind a made-up pointer do that (page 0; 0xA6530, 0x21E6D0): OWN_CODE. Such a run says nothing either, but is no limit."""
        b, e = self.block; self.block = a, a + size
        if a == self.store and b <= a and a + size <= e and one_store(bytes(mu.mem_read(a, size))): self.lost = True; self.end = OWN_CODE if self.invented(a) and self.into[0] < e and b < self.into[1] else "silent hook"; mu.emu_stop()
        if span[0] <= a < span[1]: self.seen.update(range(a, a + size))
    def written(self):
        """Every byte written, with its last value, from memory and not only from the hook; and those of them that held the same value before."""
        idle = set(); pages = {}
        for a, old in self.first.items():
            new = self.mu.mem_read(a, len(old))
            if new != old: pages.update((a + p, (new[p:p + 4096], old[p:p + 4096])) for p in range(0, len(old), 4096) if new[p:p + 4096] != old[p:p + 4096])
        for p, (x, y) in pages.items(): self.writes.update((p + i, x[i]) for i in range(4096) if x[i] != y[i])
        for a in self.writes:
            if a & ~4095 not in self.pages: continue                 # our own literals and code, or a store past the last address: what the hook saw counts
            if a & ~4095 not in pages: idle.add(a); self.writes[a] = self.mu.mem_read(a, 1)[0]
            elif pages[a & ~4095][0][a & 4095] == pages[a & ~4095][1][a & 4095]: idle.add(a); self.writes[a] = pages[a & ~4095][0][a & 4095]
        return self.writes, idle
    def call(self, start, span, regs, args, limit):
        mu = self.mu; esp = STACK + 0xF0000; mu.mem_write(STACK + 0xD0000, random.Random(self.seed).randbytes(0x30000)); mu   # garbage, so that reading an uninitialised local shows
        mu.mem_write(esp, struct.pack(f"<I{len(args)}I", STOP, *args)); mu.reg_write(X.UC_X86_REG_ESP, esp)
        x = random.Random(~self.seed)                                        # a static function may take a float in xmm0 to xmm7: left at 0, only that value was ever tested
        for k in range(8): mu.reg_write(X.UC_X86_REG_XMM0 + k, argument(x, "float4"))
        for r, v in regs.items(): mu.reg_write(r, v)
        before = mu.reg_read(X.UC_X86_REG_EAX), mu.reg_read(X.UC_X86_REG_EDX), mu.reg_read(X.UC_X86_REG_XMM0)
        mu.hook_add(U.UC_HOOK_BLOCK, self.blocks, span)
        for at, op in two_nans(start, mu.mem_read(start, span[1] - start)).items(): mu.hook_add(U.UC_HOOK_CODE, self.nans, op, at, at)
        t0 = time.time()
        try: mu.emu_start(start, STOP, timeout=self.patience * 1000000, count=limit)
        except U.UcError as e: self.end = self.end or str(e).split("(")[0].strip()
        if not self.end and mu.reg_read(X.UC_X86_REG_EIP) != STOP: self.end = "time limit" if time.time() - t0 > .95 * self.patience else "instruction limit"
        writes, idle = self.written() if not self.end else (self.writes, set())
        return dict(end=self.end, eax=mu.reg_read(X.UC_X86_REG_EAX), edx=mu.reg_read(X.UC_X86_REG_EDX), pop=mu.reg_read(X.UC_X86_REG_ESP) - esp, keep=[mu.reg_read(r) for r in KEEP], before=before, st0=mu.reg_read(X.UC_X86_REG_FP0 + (mu.reg_read(X.UC_X86_REG_FPSW) >> 11 & 7)), under=[raw80(mu.reg_read(X.UC_X86_REG_FP0 + k)) for k in range((mu.reg_read(X.UC_X86_REG_FPSW) >> 11 & 7) + 1, 8)] if mu.reg_read(X.UC_X86_REG_FPSW) >> 11 & 7 else [],      # UC_X86_REG_ST0 gives the mantissa only: no sign, no exponent
                    xmm0=mu.reg_read(X.UC_X86_REG_XMM0), fpu=(mu.reg_read(X.UC_X86_REG_FPSW) >> 11 & 7, mu.reg_read(X.UC_X86_REG_EFLAGS) >> 10 & 1), writes=writes, idle=idle, lost=self.lost)

def raw80(v):
    m, e = v if isinstance(v, tuple) else (v & (1 << 64) - 1, v >> 64); return ("nan",) if e & 0x7FFF == 0x7FFF and m << 1 & (1 << 64) - 1 else (0, 0) if not m else (m, e)      # all 80 bits; every nan and both zeros count as one value
def f80(v):
    m, e = v if isinstance(v, tuple) else (v & (1 << 64) - 1, v >> 64); s = -1 if e & 0x8000 else 1; e &= 0x7FFF
    if e == 0x7FFF: return "nan" if m << 1 & (1 << 64) - 1 else s * float("inf")
    return s * m * 2.0 ** (e - 16383 - 63) if e - 16446 > -1070 else 0.0

def low(v, size):
    x, = struct.unpack("<f" if size == 4 else "<d", (v & (1 << 8 * size) - 1).to_bytes(size, "little")); return "nan" if x != x else x    # every nan and both zeros count as one value

def returns(path, name):
    """(kind, size) of the declared result, typedefs and enumerations resolved. A type that is not understood ends the test: the result would silently not be compared."""
    q, u = declaration(path, name)
    t = A.signature(q, u["layouts"])[1]
    if t == "void": return "void", 0
    size, k = A.shape(t, u["layouts"], u["typedefs"]); r = A.abi(t, u["layouts"], u["typedefs"])
    if size is None: sys.exit(f"{name}: result type {t} is not understood")
    return r, size

DELETING = re.compile(r"\?\?_[GE]\w+@@UAEPAXI@Z")                        # a deleting destructor of a class, virtual and public: this in ecx, the flags on the stack, the object comes back. No other form
def declaration(path, name):
    u, = A.units([os.path.abspath(path)]); q = [q for n, q, st, body, w, m in u["functions"] if body and (n == name or m.lstrip("_\x01") == name)] or [q for n, q, st, body, w, m in u["functions"] if n == name or m.lstrip("_\x01") == name]
    if not q and DELETING.fullmatch(name): return "void *(unsigned int) __attribute__((thiscall))", u      # nobody writes it down: the compiler makes it, and its name says all of it
    if not q: sys.exit(f"{name}: no declaration found")
    return q[-1], u

def params(path, name):
    """kinds of the declared parameters, so that a pointer gets a pointer and a count a small number"""
    q, u = declaration(path, name); r = returns(path, name); out = ["ptr"] if r[0].startswith("rec") and r[1] not in (1, 2, 4, 8) else []      # a large result goes through a hidden pointer
    for t in A.signature(q, u["layouts"])[2] or []:
        s, k = A.shape(t, u["layouts"], u["typedefs"]); out += ["ptr"] if k == "ptr" else [k + str(s)] if k in ("int", "float") else ["any"] * (((s or 4) + 3) // 4)
        if s == 8 and k in ("int", "float"): out.append("any")
    return out

ORIGINAL = []
def original():
    if not ORIGINAL: ORIGINAL.append(K.Original())
    return ORIGINAL[0]
def takes(va, size, body):
    """what the original and ours take from outside, each as callconv.inputs says it"""
    if not ORIGINAL: ORIGINAL.append(K.Original())
    o = ORIGINAL[0]; md = o.md; return K.inputs(codemap.disasm(md, o.read(va, size), va), va, o.cleans), K.inputs(codemap.disasm(md, body, va), va, o.cleans)          # ours is linked for the address of the original

def others(path, name, statics):
    """private functions of the file that the tested one calls, directly or not, and that take their arguments in other registers than the original's"""
    (_, rc, text, obj), = C.compile_all([os.path.abspath(path)]); addr, read, sizes = C.load_syms(), C.load_xbe(), original().sizes; fs = {f[0]: f for f in C.functions(obj)} if obj else {}; out = []; todo = [name]; done = {name}
    while todo:
        for _, (sn, *_), _ in fs[todo.pop()][2]:
            n = sn.lstrip("_"); a = C.lookup(addr, n)
            if n in done or n not in fs or n not in statics or a not in sizes: continue
            done.add(n); todo.append(n); body = bytes(C.link(*fs[n], a, addr, read)[0]); theirs, ours = takes(a, sizes[a], body)
            if set(theirs[0]) != set(ours[0]): out.append(n)
    return out

def located(kinds, regs, words, method):
    """kinds of the words on the stack. With arguments in registers the declaration does not say which these are: a word gets the kind that every way to leave out
    the ones in registers gives it, else what the code does with it."""
    general = [k for k in regs if not k.startswith("xmm")]
    if method or not regs or not words and not kinds: return kinds
    n = max(words, default=-1) + 1; fits = lambda d, w: w == "any" or (d == "float4") == (w == "float")
    ways = [c for c in itertools.combinations(kinds, n) if all(fits(c[k], w) for k, w in words.items())] if len(kinds) <= 16 else []
    seen = {"ptr": "ptr", "float": "float4", "int": "int4", "any": "any"}
    return [ways[0][k] if ways and len({c[k] for c in ways}) == 1 else seen[words.get(k, "any")] for k in range(n)]

def paired(o, n, static):
    """(register of the original, ours) if exactly one argument is taken in another register and the function is private to its file"""
    a, b = set(o[0]) - set(n[0]), set(n[0]) - set(o[0])
    return (min(a), min(b)) if static and o[2] and n[2] and len(a) == len(b) == 1 and min(a).startswith("xmm") == min(b).startswith("xmm") else None

def argument(r, k, ints=None, ordinary=None, seed=0, near=()):
    if ordinary and (k == "float4" or k == "any" and r.random() < .5): return number(r, ordinary, seed, near)
    if k == "ptr" and r.random() < .93: return ARENA + r.randrange(0, 0x40000) * 16
    if k == "float4": return struct.unpack("<I", struct.pack("<f", r.choice((0.0, 1.0, -1.0, 0.5, r.uniform(-4, 4), r.uniform(-1000, 1000), r.uniform(-4, 4)))))[0] if r.random() < .9 else r.choice(SPECIAL)
    if k.startswith("int") and ints: return r.randint(*ints) & 0xFFFFFFFF
    if k.startswith("int"): return r.randrange(0, 40) if r.random() < .8 else r.choice(SPECIAL)
    return r.choice((word(r), r.choice(SPECIAL), ARENA + r.randrange(0, 0x40000) * 16))

def lobby_bytes(teams):
    """Retail 2EDCE0..2EDD86. Include every store even if it leaves the old value."""
    words = dict.fromkeys((0x7894F4, 0x761C64, 0x761C58, 0x7625F4), 0)
    words[0x761C7C] = 1
    for base in (0x761C68, 0x761BDC):
        for i in range(4): words[base + 4*i] = 0
    for i in range(16):
        slot = 0x777288 + 0x124*i
        words[slot] = 1 if teams else i + 1
        words[slot + 0xD0] = 0x3F800000
        words[slot + 0xD4] = 0 if teams else 1
    return {a+i: b for a, w in words.items() for i, b in enumerate(struct.pack("<I", w))}

def lobby_errors(expected, writes):
    return sorted(a for a in expected.keys() | writes.keys() if expected.get(a) != writes.get(a))

def lobby_check(m, result, side):
    def before(a):
        return next((data[a-p] for p, data in m.first.items() if p <= a < p+len(data)), None)
    flag = before(0x7DE458)
    if flag is None: return [f"{side} lobby flag unavailable"]
    expected = lobby_bytes(flag & 1)
    writes = result["writes"]
    errors = lobby_errors(expected, writes)
    if not errors: return []
    a = errors[0]
    final = m.mu.mem_read(a, 1)[0] if a & ~4095 in m.pages else None
    hits = [(hex(pc), hex(p), size, value) for pc, p, size, value in m.lobby_stores if p <= a < p+size]
    return [f"{side} lobby: {len(errors)} wrong bytes, first {a:#x} expected {expected.get(a)}, map {writes.get(a)}, "
            f"before {before(a)}, after {final}, idle {a in result['idle']}, hooks {hits}"]

def differ(o, n, ret):
    kind, size = ret; out = []
    if kind.startswith("rec"): kind, size = ("word", size) if size in (1, 2, 4) else ("qword", 8) if size == 8 else ("word", 4)       # in registers, or the hidden pointer comes back
    if o["pop"] != n["pop"]: out.append(f"pops {n['pop'] - 4} argument bytes, original {o['pop'] - 4}")
    if o["keep"] != n["keep"]: out.append("changes a register the caller relies on")
    if kind == "word" and (o["eax"] ^ n["eax"]) & ((1 << 8 * size) - 1): out.append(f"returns {n['eax']:#x}, original {o['eax']:#x}")
    if o["fpu"] != n["fpu"]: out.append("leaves a different number of values on the x87 stack, or another direction flag")
    if o["fpu"] == n["fpu"] and (o["under"] != n["under"] or kind not in ("float", "double") and o["fpu"][0] and raw80(o["st0"]) != raw80(n["st0"])): out.append("leaves another value on the x87 stack")
    if kind == "qword" and (o["eax"], o["edx"]) != (n["eax"], n["edx"]): out.append("64-bit result differs")
    if kind in ("float", "double") and o["fpu"][0] == n["fpu"][0] == 0:                      # nothing on the x87 stack: a static function that returns in xmm0
        if low(o["xmm0"], size) != low(n["xmm0"], size): out.append(f"returns {low(n['xmm0'], size)!r} in xmm0, original {low(o['xmm0'], size)!r}")
    elif kind in ("float", "double") and raw80(o["st0"]) != raw80(n["st0"]): out.append(f"returns {f80(n['st0'])!r}, original {f80(o['st0'])!r}")
    bad = sorted(a for a in o["writes"].keys() | n["writes"].keys() if o["writes"].get(a) != n["writes"].get(a))
    if bad: a = bad[0]; out.append(f"{len(bad)} bytes of memory differ, first at {a:#x}: {n['writes'].get(a)}, original {o['writes'].get(a)}")
    return out

def alike(o, n, ret):
    """a float result that counts as equal and is not the same bits: the other zero, or another NaN"""
    kind, size = ret
    if kind not in ("float", "double"): return ""
    if o["fpu"][0]: x, y, v = tuple(o["st0"]), tuple(n["st0"]), f80(o["st0"])
    else: x, y, v = o["xmm0"] & (1 << 8 * size) - 1, n["xmm0"] & (1 << 8 * size) - 1, low(o["xmm0"], size)
    return "" if x == y else "NaN with other bits" if v == "nan" else "zero with the other sign"

def unseen(kind, places, put, static):
    """why the declared result was not observed, or nothing"""
    if kind == "void" or not places and not put: return ""
    if not put: return "the original never sets the place of the declared result"
    if kind in ("float", "double") and "xmm0" in places and ("x87" in places or not static): return "a float result in xmm0, where only a private function can have it" if not static else "a float result now on the x87 stack, now in xmm0"
    return ""

def channel(kind, size, o):
    """(where the result of this run was compared, did the original put anything there)"""
    if kind.startswith("rec"): kind, size = ("word", size) if size in (1, 2, 4) else ("qword", 8) if size == 8 else ("word", 4)
    if kind == "void": return None, True
    if kind in ("float", "double"): return ("x87", True) if o["fpu"][0] else ("xmm0", o["xmm0"] != o["before"][2])
    return ("edx:eax", o["eax"] != o["before"][0] or o["edx"] != o["before"][1]) if kind == "qword" else ("eax" if size == 4 else "ax" if size == 2 else "al", o["eax"] != o["before"][0])

GAME_FPCW = 0x7F                                                            # the game sets the x87 to 24 bits at its start: _controlfp(_PC_24) at 0x23944
def compare(*a, **k):
    with C.slots.gate("test"): return _compare(*a, **k)

def _compare(path, name, runs=200, seed=1, fpcw=GAME_FPCW, limit=30000, case=None, size=None, ints=None, only=None, nans=False):
    """only: these runs and no others, and note what they read (keep()). nans: every run with many different NaNs among its numbers"""
    q, u = declaration(path, name); statics = {f[0] for f in u["functions"] if f[2] == "static"}; apart = [] if case else others(path, name, statics)
    va, new, mem, body = build(path, name, apart); secs = sections(); ret = returns(path, name); kinds = params(path, name); size = size or original().sizes.get(va) or len(body); constant = ints and ints[0] >= ints[1]; ok = inconclusive = 0; bad = []; seen = set(); mine = set(); why = {}; places = {}; put = 0
    static = name in statics; method = "thiscall" in q or "::" in name or name.startswith("?")
    theirs, own = takes(va, size, body); kinds = located(kinds, theirs[0], theirs[1], method); pair = None if case else paired(theirs, own, static)
    if constant and not case: sys.exit("--ints needs a range: with one value every run is the same")
    near = None if case else constants(va); usual = None if near is None else dict.fromkeys(KINDS, 0); other = {}
    reads = {}; given = {}; outcome = None; marks = {}
    for i in only or range(runs + (runs // 5 * len(KINDS) if usual else 0)):
        ordinary = "nans" if nans else KINDS[(i - runs) % len(KINDS)] if i >= runs else None                                                 # the first runs keep the inputs they always had
        r = random.Random(seed * 1000003 + i); regs = {k: word(r) for k in KEEP + (X.UC_X86_REG_EAX, X.UC_X86_REG_ECX, X.UC_X86_REG_EDX)}; args = [argument(r, k, ints, ordinary, seed * 7919 + i, near) for k in (kinds + ["any"] * 12)[:max(12, len(kinds))]]
        x = random.Random(~(seed * 1000003 + i))                             # apart from r, so that functions with all their arguments on the stack keep their inputs
        for k, w in sorted(theirs[0].items()):
            if w in ("ptr", "int") and not k.startswith("xmm"): regs[NAMED[k]] = argument(x, "ptr" if w == "ptr" else "int4", ints if w == "int" else None)
        if pair: v = regs.get(NAMED[pair[0]], argument(x, "float4")); regs[NAMED[pair[0]]] = regs[NAMED[pair[1]]] = v
        if case: regs.update({getattr(X, "UC_X86_REG_" + k.upper()): v for k, v in case.get("registers", {}).items()}); args = case["stack"] + args[len(case["stack"]):]
        for patience in (1, 15):                                             # a second of real time is not much on a busy computer: a run that needed more is made again
            a = Machine(secs, mem, seed * 7919 + i, fpcw, case, ordinary, near or ())
            if va == 0x2EDCE0: a.lobby_stores = []
            a.patience = patience; only and a.watch(); o = a.call(va, (va, va + size), regs, args, limit); b = Machine(secs, mem, seed * 7919 + i, fpcw, case, ordinary, near or ())
            if va == 0x2EDCE0: b.lobby_stores = []
            b.patience = patience; only and b.watch(); n = b.call(new, (new, new + len(body)), regs, args, limit)
            if "time limit" not in (o["end"], n["end"]): break
        if only: given = dict(regs=regs, args=args); [reads.update((x, m.first[x & ~4095][x & 4095] if x & ~4095 in m.first else None) for x in m.reads) for m in (b, a)]
        if o["end"] or n["end"]:
            if apart_ends(o["end"], n["end"]): bad.append((i, [f"ours ends with {n['end']}, original with {o['end']}"])); marks[i] = mark(o, n, bad[-1][1])
            else: inconclusive += 1; w = next((e for e in (o["end"], n["end"]) if e in LIMITS), o["end"] or n["end"]); why[w] = why.get(w, 0) + 1
            if sum(why.get(k, 0) for k in LIMITS) >= 8: break               # the verdict can no longer be SAME
            continue
        if case: outcome = o["writes"], n["writes"]
        where, there = channel(*ret, o); put += there; behind = [v for v in args + list(regs.values()) if ARENA <= v < ARENA + 0x400000]; w = o["writes"].keys() | n["writes"].keys()
        for k in [where] * bool(where) + ["memory"] * bool(w) + ["output parameters"] * any(p <= x < p + 4096 for p in behind for x in w): places[k] = places.get(k, 0) + 1
        d = differ(o, n, ret)
        if va == 0x2EDCE0:
            d.extend(lobby_check(a, o, "original"))
            d.extend(lobby_check(b, n, "ours"))
        usual and ordinary in usual and usual.update({ordinary: usual[ordinary] + 1}); e = "" if d else alike(o, n, ret); other.update({e: other.get(e, 0) + 1} if e else {}); ok += not d; seen |= a.seen; mine |= b.seen          # only conclusive runs count as coverage
        if d: bad.append((i, d)); marks[i] = mark(o, n, d)
    return dict(marks=marks, address=va, ok=ok, bad=bad, inconclusive=inconclusive, why=why, covered=len([x for x in seen if va <= x < va + size]) / size, ours=len([x for x in mine if new <= x < new + len(body)]) / len(body), body=body, compared=places, ordinary=usual, alike=other, reads=reads, given=given, outcome=outcome, put=put if ret[0] != "void" else None, unseen=unseen(ret[0], places, put, static), pair=pair, apart=apart, kinds=kinds, regs=(theirs[0], own[0]))

def mark(o, n, d):
    """16 letters for the whole difference of a run: what is said about it, the results, and every byte that differs with both values"""
    import hashlib
    whole = [] if o["end"] or n["end"] else [[x[k] for x in (o, n)] for k in ("eax", "edx", "pop", "keep", "st0", "xmm0", "fpu")] + [(a, o["writes"].get(a), n["writes"].get(a)) for a in sorted(o["writes"].keys() | n["writes"].keys()) if o["writes"].get(a) != n["writes"].get(a)]
    return hashlib.sha256(repr((d, whole)).encode()).hexdigest()[:16]
def the_difference(r):
    """the runs that differ and what differs there. The inputs come from the seed, so the same difference gives the same text; another one, or one more, another"""
    return "; ".join(f"run {i}: {d[0]} #{r['marks'][i]}" for i, d in r["bad"])
def constants_of(name, code, rels, sec, start, content, va, syms, read):
    """[(offset, what stands there)] of every place that check.py could not resolve: the bytes of the constant, a text up to its end; else the name"""
    done = {x[0] for x in C.link(name, code, rels, sec, start, content, va, syms, read)[3]}; out = []
    for off, (sn, sv, ss, _, _), t in rels:
        if off in done: continue
        b = bytes(content(ss)[sv:]) if ss > 0 and t == 6 else b""; end = b.find(b"\0") + 1; out.append((off, struct.unpack_from("<I", code, off)[0], (b[:end] if end > 1 and all(9 <= c < 127 for c in b[:end - 1]) and not sn.startswith("__real") else b).hex() or sn))
    return out
def code_marks(rows):
    """{address: hash of our code} of functions without a match: the bytes AND the constants that check.py leaves open there. The hash of the bytes alone was the same with all 17 constants of 0x1028E0 changed"""
    import hashlib
    want = {(r["file"], r["name"]): r for r in rows}; read, syms = C.load_xbe(), C.load_syms(); out = {}
    for path, rc, text, obj in C.compile_all(sorted({j(*r["file"].split("/")) for r in rows})):
        rel = os.path.relpath(path, C.ROOT).replace(os.sep, "/")
        for f in C.functions(obj) if obj else ():
            r = want.get((rel, f[0]))
            if r: out[r["address"]] = hashlib.sha256(r["code"] + repr(constants_of(*f, r["address"], syms, read)).encode()).hexdigest()
    return out
def apart_ends(x, y):
    """one side ended, the other broke off: a difference, unless one stood at a limit. That made-up code changed itself on one side only is one too, however the other ended"""
    return not LIMITS & {x, y} and ((x is None) != (y is None) or (x == OWN_CODE) != (y == OWN_CODE))
LIMITS = {"instruction limit", "time limit", "memory limit", "silent hook"}
def verdict(r, need=50):
    if r["bad"]: return "DIFFERENT", ""
    why = [f"{r['ok']} conclusive runs of {need} needed"] * (r["ok"] < need) + [f"{n} runs hit the {k}" for k, n in r["why"].items() if k in LIMITS] + [f"only {r['covered']:.0%} of the code executed"] * (r["covered"] < .9) + [f"only {r['ours']:.0%} of our code executed"] * (r["ours"] < .9) + [f"calculates with floats, but only {n} conclusive runs on {k}" for k, n in (r.get("ordinary") or {}).items() if n < max(1, need // 5)] + ([f"the result was not observed: {r['unseen']}"] if r.get("unseen") else []) + ([f"takes an argument in {r['pair'][1]}, the original in {r['pair'][0]}: compared with the same value in both"] if r.get("pair") else []) + ([f"calls our own {', '.join(r['apart'])}, which takes arguments in other registers than the original's"] if r.get("apart") else [])
    return ("INCOMPLETE", "; ".join(why)) if why else ("SAME", "")

def told(r):
    """what was compared, and what the verdict does not say by itself"""
    n = r["ok"] + len(r["bad"])
    if not n: return "nothing"
    a = [f"{k} {v}" for k, v in r.get("compared", {}).items()] + ["registers, stack"] + [f"{k} {v}" for k, v in (r.get("ordinary") or {}).items()]
    if r.get("put") is not None and r["put"] < n: a.append(f"the original set the result in {r['put']} of {n}")
    return ", ".join(a + [f"equal but not the same bits: {k} {v}" for k, v in r.get("alike", {}).items()])
def show(name, r):
    print(f"{' '.join(verdict(r)):9} {r['address']:#x} {name}: {r['ok']} runs the same, {len(r['bad'])} different, {r['inconclusive']} inconclusive {r['why'] or ''}, {r['covered']:.0%} of the original's code executed; compared: {told(r)}")
    for i, d in r["bad"][:3]: print(f"  run {i}: " + "; ".join(d))

SEEDS = 1, 77, 5303
def kept(va):
    """by the function a file names, not by the name of the file: the four crossing_*.json of 0xC64A0 were not found"""
    d = j("tests", "replay"); out = [json.load(open(os.path.join(d, n))) for n in (sorted(os.listdir(d)) if os.path.isdir(d) else ()) if n.endswith(".json")]; at = C.load_syms(); return [c for c in out if (C.lookup(at, c["function"]) or C.lookup(at, "_" + c["function"])) == va]
def drawn(given): import hashlib; return hashlib.sha256(json.dumps([sorted(map(list, given["regs"].items())), given["args"]]).encode()).hexdigest()[:16]
def replay(c):
    """a kept input again on the present text. `drawn`: the input is made again by the tester's own generator, from everything that decides it"""
    path = j(*c["file"].split("/")); d = c.get("drawn"); word = int(c["fpcw"], 16) if "fpcw" in c else GAME_FPCW
    if d:
        r = _compare(path, c["function"], d["runs"], c["seed"], word, ints=d["ints"] and tuple(d["ints"]), only=[d["run"]])
        if drawn(r["given"]) != d["check"]: r.update(ok=0, inconclusive=1, why={"the generator draws another input now": 1})      # the case is lost, not passed
        return r
    r = _compare(path, c["function"], 1, c["seed"], word, case=c)
    if "expected" in c and r["outcome"] and r["outcome"][0] != {int(a, 16) + i: x for a, h in c["expected"] for i, x in enumerate(bytes.fromhex(h))}: r.update(ok=0, bad=[], inconclusive=1, why={"the original does not write the recorded bits": 1})
    return r
def keep(path, name, seed, run, ints=None, runs=200, fpcw=GAME_FPCW, folder=None):
    """A run that differs becomes a permanent case in tests/replay: registers, arguments and every made-up byte that was read. Bytes of the original's own data are not written down. Returns the file, or why not.
    runs: how many the test was asked for. It belongs to the input: from that number on the tester draws other kinds of numbers, so run 251 of 400 is not run 251 of 200 (until 2026-12-23 always 200 was taken here, and such a
    failure was lost as "does not differ again"). A difference that the bytes do not show by themselves is kept as `drawn`. A file that is there is never written over."""
    import hashlib
    r = _compare(path, name, runs, seed, fpcw, ints=ints, only=[run])
    if not r["bad"]: return "the run does not differ again"
    held = [(va, va + len(raw)) for va, _, raw in sections()]; mem = []
    for a in sorted(x for x, v in r["reads"].items() if v is not None and not any(p <= x < q for p, q in held) and not STACK <= x < STACK + 0x100000 and not NEW <= x < NEW + 0x1000000):
        if mem and a == mem[-1][0] + len(mem[-1][1]): mem[-1][1].append(r["reads"][a])
        else: mem.append((a, bytearray([r["reads"][a]])))
    regs = {k: r["given"]["regs"][v] for k, v in NAMED.items() if v in r["given"]["regs"]}; regs["ebp"] = r["given"]["regs"][X.UC_X86_REG_EBP]
    how = f"seed {seed}, run {run}" + (f" of {runs}" if runs != 200 else "") + (f", whole numbers {ints[0]}:{ints[1]}" if ints else "") + (f", x87 control word {fpcw:X}" if fpcw != GAME_FPCW else "")
    c = dict(about=f"{r['address']:#x}: {r['bad'][0][1][0]}. Made-up numbers: {how}", file=os.path.relpath(os.path.abspath(path), C.ROOT).replace(os.sep, "/"), function=name, seed=seed, failed=hashlib.sha256(r["body"]).hexdigest(),
             registers=regs, stack=r["given"]["args"], memory=[[hex(a), bytes(x).hex()] for a, x in mem])
    if fpcw != GAME_FPCW: c["fpcw"] = f"{fpcw:X}"
    if not replay(c)["bad"]:                                                 # what a callee or a second pointer brings in is not among the bytes
        c = {k: v for k, v in c.items() if k not in ("registers", "stack", "memory")}; c["about"] += "; made again by the tester"; c["drawn"] = dict(runs=runs, run=run, ints=ints and list(ints), check=drawn(r["given"]))
        if not replay(c)["bad"]: return "the case does not show the difference by itself, nor when it is made again"
    text = json.dumps(c, indent=1) + "\n"; folder = folder or j("tests", "replay"); os.makedirs(folder, exist_ok=True); base = f"{r['address']:06x}_{seed}_{run}" + (f"_of{runs}" if runs != 200 else "") + (f"_i{ints[0]}_{ints[1]}" if ints else "") + (f"_x{fpcw:X}" if fpcw != GAME_FPCW else "")
    for z in ("", *"bcdefghij"):
        n = os.path.join(folder, base + z + ".json")
        if os.path.exists(n) and open(n).read() != text: continue
        open(n, "w", newline="\n").write(text); return n
    return "ten other cases have this name already"

def with_nans(y):
    """what the runs with many NaNs say against a function: "" for nothing. None that came to its end is not the same as none different"""
    return f"{len(y['bad'])} runs differ, first {y['bad'][0]}" if y["bad"] else "" if y["ok"] else "no run came to its end"
def failing(results):
    """the kept inputs that do not say SAME: a difference, or a run that did not come to its end, which says nothing"""
    return [about for about, r in results if r["bad"] or r["ok"] != 1]
def record(name, path, r, ints=""):
    import hashlib
    old = failing([(c["about"], replay(c)) for c in kept(r["address"])])
    if verdict(r)[0] == "SAME" and old: print(f"not recorded: an input kept in tests/replay does not say SAME: {old}"); return
    if verdict(r)[0] != "SAME": print("not recorded: the verdict must be SAME"); return
    p = j("config", "equivalent.csv"); rows = [x for x in csv.DictReader(open(p)) if int(x["address"], 16) != r["address"]] if os.path.exists(p) else []
    rows.append(dict(address=f"{r['address']:#08x}", name=name, file=os.path.relpath(os.path.abspath(path), C.ROOT).replace(os.sep, "/"), sha=hashlib.sha256(r["body"]).hexdigest(), runs=r["ok"], covered=f"{r['covered']:.2f}", ints=ints, compared=told(r)))
    with open(p, "w", newline="") as f: w = csv.DictWriter(f, ["address", "name", "file", "sha", "runs", "covered", "ints", "compared"], restval=""); w.writeheader(); w.writerows(sorted(rows, key=lambda x: x["address"]))
    print("recorded")

def one_test(f):
    t = open(j("tests", "diff", f)).read(); m = re.search(r"EXPECT: (\w+) (\w+)", t)
    return f, m.groups(), compare(j("tests", "diff", f), m.group(2), runs=90, ints=(lambda d: d and tuple(map(int, d.groups())))(re.search(r"INTS: (-?\d+):(\d+)", t)))

def selftest():
    from concurrent.futures import ProcessPoolExecutor
    fails = 0; fs = sorted(os.listdir(j("tests", "diff"))); A.units([j("tests", "diff", f) for f in fs])
    for teams in (0, 1):
        expected = lobby_bytes(teams)
        extra = {**expected, 0x226182: 87}
        missing = expected.copy()
        del missing[0x761C64]
        wrong = {**expected, 0x761C7C: 0}
        ok = (len(expected) == 244 and expected[0x777288 + 15*0x124] == (1 if teams else 16)
              and expected[0x77735C] == 1-teams and not lobby_errors(expected, expected.copy())
              and lobby_errors(expected, extra) == [0x226182] and lobby_errors(expected, missing) == [0x761C64]
              and lobby_errors(expected, wrong) == [0x761C7C])
        from types import SimpleNamespace
        initial = {0x7DE458: bytes([teams]), 0x226182: b"W", 0x761C64: bytes(4)}
        probe = SimpleNamespace(first=initial, pages={0x226000}, lobby_stores=[(0x1234, 0x226182, 1, 87)],
                                mu=SimpleNamespace(mem_read=lambda a, size: initial[a][:size]))
        for side in ("original", "ours"):
            def check_map(data):
                return lobby_check(probe, dict(writes=data, idle={0x226182, 0x761C64} & data.keys()), side)
            detail = " ".join(check_map(extra))
            ok = (ok and not check_map(expected) and bool(check_map(missing)) and bool(check_map(wrong))
                  and "before 87, after 87, idle True" in detail and "0x1234" in detail)
        print("ok" if ok else "FAIL", "lobby stores, extra idle, missing zero and wrong value, teams", teams)
        fails += not ok
    if len(fs) < 25: print("FAIL some of the deliberate failure cases are missing"); fails = 1
    with ProcessPoolExecutor(4) as pool: results = list(pool.map(one_test, fs))
    for f, m, r in results:
        got = verdict(r, 50)[0]
        print(f"{'ok  ' if got == m[0] else 'FAIL'} {f}: expected {m[0]}, got {got} ({r['ok']} same, {len(r['bad'])} different, {r['inconclusive']} inconclusive)"); fails += got != m[0]
    import verdict as D_; return D_.close(fails)                              # not `verdict`: that name is the function above, and the self-test broke off for it

def recorded():
    """{address: row} of config/equivalent.csv"""
    p = j("config", "equivalent.csv"); return {int(r["address"], 16): r for r in csv.DictReader(open(p))} if os.path.exists(p) else {}
def asked(address, eq):
    """(runs, whole numbers) for --partials: 70, but a recorded function as it was recorded. With 70 runs 0x486C0 reached 84% of its code and came out inconclusive beside its own record"""
    return (200, tuple(map(int, eq[address]["ints"].split(":"))) if eq[address]["ints"] else None) if address in eq else (70, None)
def one_partial(x):
    n, ints = asked(x[2], recorded())
    try: return x, compare(j(*x[0].split("/")), x[1], n, ints=ints), None
    except SystemExit as e: return x, None, str(e)
    except Exception as e: return x, None, repr(e)

def partials():
    """Every written function that does not match, in parallel. Results also go to build/partials.json."""
    from concurrent.futures import ProcessPoolExecutor
    rows, _ = C.check_all(C.sources()); todo = [(r["file"], r["name"], r["address"]) for r in rows if r["status"] == "DIFF" and not r["name"].startswith("ehhandler$")]; n = {}; out = []
    with ProcessPoolExecutor(6) as pool:
        for x, r, err in pool.map(one_partial, todo):
            k, reason = ("incomplete", err) if err else (lambda v: (v[0].lower(), v[1]))(verdict(r)); n[k] = n.get(k, 0) + 1
            out.append(dict(file=x[0], name=x[1], address=x[2], result=k, detail=reason or (r["bad"][0][1] if r["bad"] else None), ok=r and r["ok"], inconclusive=r and r["inconclusive"], covered=r and r["covered"]))
            if k == "different" or err: print(f"{k.upper()} {x[2]:#x} {x[1]} ({x[0]}): {err or '; '.join(r['bad'][0][1])[:150]}")
    json.dump(out, open(j("build", "partials.json"), "w"), indent=1); print(n, f"{len(out)} of {len(todo)} tested"); return 1 if n.get("different") else 2 if n.get("incomplete") or len(out) != len(todo) else 0

def main():
    a = sys.argv[1:]; opt = lambda n, d, c=int: c(a[a.index(n) + 1]) if n in a else d
    if "--selftest" in a: return selftest()
    if "--partials" in a: return partials()
    if "--case" in a: c = json.load(open(a[a.index("--case") + 1])); r = replay(c); show(c["function"], r); return 1 if r["bad"] else 0 if r["ok"] else 2
    r = compare(a[0], a[1], opt("--runs", 200), opt("--seed", 1), opt("--fpcw", GAME_FPCW, lambda v: int(v, 16)), ints=opt("--ints", None, lambda v: tuple(map(int, v.split(":"))))); show(a[1], r)
    y = None
    if "--nans" in a: y = compare(a[0], a[1], opt("--runs", 200), opt("--seed", 1), ints=opt("--ints", None, lambda v: tuple(map(int, v.split(":")))), nans=True); print("many NaNs:", y["ok"], "the same,", len(y["bad"]), "different,", y["inconclusive"], "without a result", y["bad"][:1])
    if "--keep" in a:                                                        # the first failing run; --keep all or --keep RUN,RUN for others
        z = a[a.index("--keep") + 1] if a.index("--keep") + 1 < len(a) else ""; named = {int(x) for x in z.split(",")} if re.fullmatch(r"[\d,]+", z) else None; bad = [i for i, _ in r["bad"]]
        for i in [x for x in bad if x in named] if named else bad if z == "all" else bad[:1]: print("kept:", keep(a[0], a[1], opt("--seed", 1), i, opt("--ints", None, lambda v: tuple(map(int, v.split(":")))), opt("--runs", 200), opt("--fpcw", GAME_FPCW, lambda v: int(v, 16))))
        print(f"runs that differ: {bad[:40]}")
    if "--record" in a:                                                      # one seed is not enough: 0x0529D0 differs with 77 alone
        for seed in SEEDS:
            x = compare(a[0], a[1], 200, seed, ints=opt("--ints", None, lambda v: tuple(map(int, v.split(":"))))); show(a[1], x)
            if verdict(x)[0] != "SAME": print(f"not recorded: seed {seed} does not say SAME"); return 1
            if seed == 1: first = x
            z = with_nans(compare(a[0], a[1], 40, seed, ints=opt("--ints", None, lambda v: tuple(map(int, v.split(":")))), nans=True))
            if z: print(f"not recorded: with many NaNs and seed {seed} {z}"); return 1
        record(a[1], a[0], first, opt("--ints", "", str))
    code = {"SAME": 0, "DIFFERENT": 1, "INCOMPLETE": 2}[verdict(r)[0]]
    return code or (1 if y and y["bad"] else 2 if y and with_nans(y) else 0)
if __name__ == "__main__":
    try:
        C.count_first([os.path.abspath(x) for x in sys.argv[1:] if x.endswith((".c", ".cpp")) and os.path.isfile(x)])
        C.slots.take("many" if "--partials" in sys.argv or "--selftest" in sys.argv else "test"); rc = main()
    except SystemExit as e:                                                  # main() returns its verdict: whoever exits is a helper that could not go on, and its 0 or 1 is no verdict
        if e.code not in (None, 0, 1) and not isinstance(e.code, str): raise
        print(f"INCOMPLETE: NOT PROCESSED: {e.code}"); rc = 2                      # nothing was compared: neither the same nor different
    sys.exit(rc)
