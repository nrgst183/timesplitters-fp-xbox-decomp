"""Which bytes of a function are instructions and which are tables. Visual C++ puts the jump tables of a `switch` and the byte tables that number the cases into the function, mostly behind its code; read as instructions
they invent loads, x87 operations, constants and stores (0xEDD40: 26 loads; 0x236070: an fsubr).

  disasm(md, code, va)   takes the place of md.disasm(code, va): the same instructions without the tables
  lite(md, code, va)     the same for md.disasm_lite
  split(code, va)        the Map: spans [(start, end, kind)] as offsets, without a gap; problems [text]
  python tools/codemap.py [ADDRESS ..]   the map of functions of the original

How: the code is followed from its first byte along jumps and calls. A `jmp [reg*4+T]` whose T lies in the function names a jump table: words that point into the function, up to the next thing that is known. A byte load
`[reg+T]` whose T lies there names a table of case numbers, each smaller than the number of cases. What is never reached is told apart: filling between blocks, code nothing jumps to, or `unknown`. Only the two kinds of tables are left out by disasm()."""
import bisect, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone
CODE, WORDS, BYTES, FILL, DEAD, UNKNOWN = "code", "jump table", "case table", "filling", "unreached code", "unknown"
TABLES = (WORDS, BYTES); MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
PADS = [bytes.fromhex(x) for x in ("8da42400000000", "8d9b00000000", "8db600000000", "8dbf00000000", "8d642400", "8d6424 00".replace(" ", ""), "8d4900", "8d5b00", "8bff", "8bc9", "8bc0", "8bd2", "90", "cc")]
JUMP = re.compile(rb"\xff\x24[\x85\x8d\x95\x9d\xa5\xad\xb5\xbd]", re.S); LOAD = re.compile(rb"(?:\x0f\xb6|\x8a)[\x80-\xbf]", re.S)      # jmp [reg*4+T]; movzx r32 / mov r8, byte [reg+T]

class Map:
    def __init__(self, spans, problems, n): self.spans, self.problems, self.size = spans, problems, n
    def tables(self): return [s for s in self.spans if s[2] in TABLES]
    def kind(self, off): i = bisect.bisect_right([s[0] for s in self.spans], off) - 1; return self.spans[i][2] if 0 <= off < self.size else None
    def parts(self):
        """the stretches between the tables, joined"""
        out = []
        for a, b, k in self.spans:
            if k in TABLES: continue
            if out and out[-1][1] == a: out[-1][1] = b
            else: out.append([a, b])
        return out

def fill(b):
    """b is nothing but filling"""
    while b:
        p = next((p for p in PADS if b.startswith(p)), None)
        if not p: return False
        b = b[len(p):]
    return True

def split(code, va):
    code = bytes(code); n = len(code)
    if not any(va <= struct.unpack("<I", code[m.end():m.end() + 4])[0] < va + n for m in JUMP.finditer(code) if m.end() + 4 <= n): return Map([(0, n, CODE)] if n else [], [], n)     # no table inside: nothing to tell apart
    known = (frozenset(), frozenset())
    while True:                                                                                          # a call that does not come back is followed into the table behind it, so the walk begins again with every table it has learnt of as a wall
        r = walk(code, va, n, *known); now = (known[0] | set(r[1]), known[1] | r[2])
        if now == known: break
        known = now
    return paint(code, va, n, *r)

def walk(code, va, n, wall_words, wall_small):
    at = {}; words, small = dict.fromkeys(wall_words, 0), set(wall_small); work = [0]; problems = []
    def follow():
        while work:
            o = work.pop()
            while 0 <= o < n and o not in at and o not in wall_words and o not in wall_small:
                i = next(MD.disasm_lite(code[o:o + 16], va + o), None)
                if i is None: problems.append(f"no instruction at {va + o:#x}"); break
                _, size, k, op = i; at[o] = size; b = code[o:o + size]
                if JUMP.match(b):
                    t = struct.unpack("<I", b[3:7])[0] - va
                    if 0 <= t < n: words.setdefault(t, 0)
                elif LOAD.match(b):
                    t = struct.unpack("<I", b[-4:])[0] - va
                    if 0 <= t < n: small.add(t)
                elif k[0] == "j" or k.startswith("loop"):
                    if op.startswith("0x"): work.append(int(op, 16) - va)
                if k in ("jmp", "ret", "int3") or k.startswith("ret"): break
                o += size
    follow()
    while True:                                                                                          # a table shows new code, new code may show a table
        grown = False
        for t in sorted(words):
            others = [x for x in list(words) + list(small) if x > t]; end = min(others + [n]); k = words[t]
            while t + 4 * k + 4 <= end:
                o = t + 4 * k; e = struct.unpack("<I", code[o:o + 4])[0] - va
                if not 0 <= e < n or any(x in at for x in range(o, o + 4)): break
                k += 1; grown = True; work.append(e); follow()
            words[t] = k
        if not grown: return at, words, small, problems

def paint(code, va, n, at, words, small, problems):
    kind = [None] * n
    def put(a, b, what):
        for x in range(a, b):
            if kind[x] not in (None, what): problems.append(f"{va + x:#x} is {kind[x]} and {what}"); return
            kind[x] = what
    for o, s in at.items(): put(o, min(o + s, n), CODE)
    for t, k in words.items():
        put(t, t + 4 * k, WORDS)
        if not k: problems.append(f"a jump table without an entry at {va + t:#x}")
    most = max(words.values(), default=0)
    for t in small:
        x = t
        while x < n and kind[x] is None and code[x] < most and x not in words: kind[x] = BYTES; x += 1
        if x == t: problems.append(f"a case table without an entry at {va + t:#x}")
    x = 0
    while x < n:
        if kind[x] is not None: x += 1; continue
        y = x
        while y < n and kind[y] is None: y += 1
        gap = code[x:y]
        if not fill(gap):                                                                                # filling in front, code nothing jumps to behind it
            z = sum(i[1] for i in MD.disasm_lite(gap, va + x)); what = DEAD if z == len(gap) else UNKNOWN
            if what == UNKNOWN: problems.append(f"{y - x} bytes at {va + x:#x} are neither reached nor filling")
        else: what = FILL
        for q in range(x, y): kind[q] = what
        x = y
    spans = []
    for x in range(n):
        if spans and spans[-1][2] == kind[x] and x not in words: spans[-1][1] = x + 1
        else: spans.append([x, x + 1, kind[x]])
    return Map([tuple(s) for s in spans], problems, n)

def disasm(md, code, va, *more):
    code = bytes(code)
    for a, b in split(code, va).parts(): yield from md.disasm(code[a:b], va + a, *more)
def lite(md, code, va, *more):
    code = bytes(code)
    for a, b in split(code, va).parts(): yield from md.disasm_lite(code[a:b], va + a, *more)

def jumped_into(md, code, va, off):
    """a place inside the code that the operand at off names, worked out into a register and jumped to at once: `add r, label; jmp r`, as hand-written copies do (0x245C0). Nothing else: the same register, no instruction between"""
    if off < 2 or code[off - 2] != 0x81 or not 0xC0 <= code[off - 1] <= 0xC7: return False      # only `add r, imm32`: `add r, [label]` reads a table, `add [r], label` works out no place in r
    i = next(md.disasm_lite(bytes(code[off - 2:off + 4]), va + off - 2, 1), None); j = next(md.disasm_lite(bytes(code[off + 4:off + 6]), va + off + 4, 1), None)
    return bool(i and j and i[1] == 6 and i[2] == "add" and j[2] == "jmp" and i[3].split(",")[0] == j[3])

def proof(code, rels, sec, start, va=0x1000000):
    """our own object against the map: the compiler marks every word of a jump table with a relocation to a label of the same function, and the operand that names a table as well. Returns (tables, words, [what is wrong])"""
    n = len(code); b = bytearray(code); own = {}
    for off, (_, sv, ss, *_), t in rels:
        if t == 6 and ss == sec and 0 <= sv - start < n and off + 4 <= n: own[off] = sv - start + struct.unpack("<I", b[off:off + 4])[0]
    for off, to in own.items(): b[off:off + 4] = struct.pack("<I", va + to)
    m = split(b, va); starts = {i[0] for x, y in m.parts() for i in MD.disasm_lite(bytes(b[x:y]), va + x)}; inside = {o for a, e, k in m.spans if k == WORDS for o in range(a, e, 4)}; named = {to for off, to in own.items() if m.kind(off) != WORDS and to}; bad = list(m.problems)
    truth = {off for off in own if off not in inside and m.kind(off) != CODE}                         # a marked word that the map does not take for an entry of a table
    bad += [f"+{o:#x} is an entry of a table, the map says {m.kind(o)}" for o in sorted(truth)[:3]] + [f"+{o:#x} is taken for an entry, the compiler has no label there" for o in sorted(inside - set(own))[:3]]
    bad += [f"+{t:#x} is named by an instruction, the map says {m.kind(t)}" for t in sorted(named) if m.kind(t) not in TABLES and not (m.kind(t) == CODE and va + t in starts and all(va + off - 2 in starts and jumped_into(MD, b, va, off) for off, to in own.items() if to == t and m.kind(off) != WORDS))][:3]
    return len(m.tables()), len(inside), bad

def main(a):
    import check as C
    read = C.load_xbe(); size = C.original_sizes()
    if a:
        for x in a: v = int(x, 16); m = split(read(v, size[v]), v); print(x, *(f"\n  {v + s:#x}-{v + e:#x} {k}" for s, e, k in m.spans), *("\n  PROBLEM " + p for p in m.problems))
        return 0
    print(__doc__); return 2
if __name__ == "__main__": sys.exit(main(sys.argv[1:]))
