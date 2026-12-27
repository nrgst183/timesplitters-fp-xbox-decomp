"""The generated object, laid out at the original addresses, gives the original's bytes; a planted wrong byte, a wrong pointer (its distance, its symbol, one that is gone)
and a pointer left as a number are seen. A data address the original hands on together with a length lies wholly in one definition of src, or in several at the original's distances: 0x75B628,
cleared over 120 bytes, was an int of 4 with five loose variables behind it, and every function matched. Needs orig/default.xbe and the objects of src/ (tools/check.py --all). usage: python tools/test_gendata.py [DIR]"""
import bisect, csv, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gendata as G, link, codemap, capstone

CLEARS = {0x3C9800: (0, 1, 2), 0x227BE0: (0, 1)}                       # memcpy, sub_227BE0. callee: which arguments are addresses, last the one that is the length

def lengths(img, functions):
    """{(address in .data or .bss, length): place}: handed to one of CLEARS by a call, or in ecx and edi or esi before a rep. NOT SEEN: other callees, lengths and addresses out of variables, loops"""
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); F = sorted(functions); out = {}; x = next(s for s in img.sections if s[0] == ".data"); data = lambda v: x[1] <= v < x[1] + x[2]
    for a, end in zip(F, F[1:]):
        if not 0x12000 <= a < 0x37C900: continue                                         # the game's own code
        L = list(codemap.disasm(md, img.read(a, min(end - a, 60000)), a))
        for k, i in enumerate(L):
            before = L[max(0, k - 12):k]
            if i.mnemonic == "call":
                to = CLEARS.get(int(i.op_str, 16) if i.op_str.startswith("0x") else 0); v = []
                for q in reversed(before):                                               # the arguments, the first one first
                    if q.mnemonic in ("call", "ret") or q.mnemonic[0] == "j" or q.op_str.startswith("esp"): break
                    if q.mnemonic == "push": v.append(int(q.op_str, 0) if re.match(r"(0x[0-9a-f]+|\d+)$", q.op_str) else None)
                found = [(v[p], v[to[-1]]) for p in to[:-1] if v[p] and data(v[p]) and v[to[-1]]] if to and len(v) > to[-1] else []
            elif i.mnemonic.startswith("rep "):
                r = {}
                for q in before:
                    m = re.match(r"(ecx|edi|esi), (0x[0-9a-f]+|\d+)$", q.op_str)
                    if m and q.mnemonic == "mov": r[m[1]] = int(m[2], 0)
                    elif q.mnemonic in ("jmp", "call", "ret") or q.mnemonic.startswith("rep"): r = {}
                    elif q.op_str[:3] in ("ecx", "edi", "esi") and q.mnemonic not in ("push", "cmp", "test"): r.pop(q.op_str[:3], None)
                found = [(r[p], r["ecx"] * (4 if i.mnemonic.endswith("d") else 1)) for p in ("edi", "esi") if "ecx" in r and data(r.get(p, 0))]
            else: continue
            for f in found: out.setdefault(f, i.address)
    return out

def places(g):
    """{address of a definition of src: (object, section, offset)}"""
    out = {}
    for o in g.objects:
        for n, v, sc, t, c in G.coff(o)[1].values():
            a = G.C.lookup(g.addr, n.lstrip("_"))
            if a in g.defs and g.defs[a][0] == n and (sc > 0 or v and c == 2): out[a] = (o, sc, v) if sc > 0 else (n, 0, 0)
    return out

def apart(g, d, at, found):
    """the lengths that run out of the definition of ours they begin in, into something that does not stand at the original's distance"""
    S = sorted(g.defs); bad = []
    def place(x):
        k = bisect.bisect_right(S, x) - 1
        if k >= 0 and x < S[k] + g.defs[S[k]][1]: o, sc, v = at.get(S[k], (S[k], 0, 0)); return o, sc, v + x - S[k]
        b = d.block(x); z = x - d.lo[b] if b else 0; cut = b == ".bss" and any(p <= z < q and z - p >= (q - p) % 16 for p, q, _ in d.cuts)      # left out of the block
        return (b, None, d.packed(b, z)) if b and not cut else (None, None, x)
    for (a, n), where in sorted(found.items()):
        o, sc, v = place(a); y = next((y for y in [*range(a, a + n, 4), a + n - 1] if place(y) != (o, sc, v + y - a)), None)
        if y is not None: bad.append((a, n, y, where))
    return bad

def main():
    out = sys.argv[1] if len(sys.argv) > 1 else G.j("build", "link")
    if not G.C.below_build(out): print("NOT PROCESSED: DIR has to lie below build/: what is written there holds values of the original"); return 2
    os.makedirs(out, exist_ok=True); good = os.path.join(out, "gamedata_test.obj"); bad = os.path.join(out, "gamedata_bad.obj")
    img = G.Image(); g = G.Game(img); d = G.Data(img, g); d.write(good); whole = open(good, "rb").read(); h = G.coff(good)[0][0]; failed = 0
    def say(what, ok): nonlocal failed; failed += not ok; print("ok  " if ok else "FAIL", what)
    say("laid out at the original addresses it equals the original", G.verify(good, d) == [])
    say("every pointer of the table is a relocation, no other", sum(1 for a in d.rel if d.block(a) == ".data") == h[7] and len(d.rel) == sum(x[1].startswith("pointer") for x in d.words))
    found = lengths(img, g.functions); at = places(g); bad_ = apart(g, d, at, found); say(f"{len(found)} data addresses with a length: each in one definition, or at the original's distances", len(found) > 100 and not bad_)
    for x in bad_: print("     %#x, %d bytes: from %#x on it is something else; %#x" % x)
    was = g.defs[0x75B628]; g.defs[0x75B628] = (was[0], 4, *was[2:]); say("a record of 120 bytes declared as an int: seen, and nothing else", [x[:2] for x in apart(g, d, at, found)] == sorted([x[:2] for x in bad_] + [(0x75B628, 120)])); g.defs[0x75B628] = was
    x = struct.unpack_from("<I", img.d, 0x118)[0] - struct.unpack_from("<I", img.d, 0x104)[0]; b = bytearray(img.d[:0x2000]); b[x + 0xB0:x + 0x1EC] = bytes(0x13C); b[x + 0x1D0:x + 0x1D4] = img.d[x + 0x1D0:x + 0x1D4]
    p = os.path.join(out, "certificate_test.bin"); open(p, "wb").write(b); link.certificate(img, p); say("an image without the keys of the certificate gets those of the user's file", open(p, "rb").read() == img.d[:0x2000]); os.remove(p)
    def plant(what, at, data, where):
        b = bytearray(whole); b[at:at + len(data)] = data; open(bad, "wb").write(b); r = G.verify(bad, d); say(f"{what}: seen", bool(r) and any(where <= a < where + 4 for a, _ in r))
    a = next(a for a in sorted(g.size) if d.block(a) == ".data" and a in d.seen and not any(x in d.rel for x in range(a, a + 4)) and any(img.read(a, 4)))
    o = h[4] + a - d.lo[".data"]; plant("wrong byte", o, bytes([whole[o] ^ 1]), a)
    rel = lambda k: struct.unpack_from("<IIH", whole, h[5] + 10 * k)
    k = h[7] // 2; off, sym, _ = rel(k); where = d.lo[".data"] + off; o = h[4] + off
    plant("pointer 4 bytes beside its place", o, struct.pack("<I", struct.unpack_from("<I", whole, o)[0] + 4), where)
    other = next(rel(i)[1] for i in range(h[7]) if rel(i)[1] != sym); plant("pointer to another symbol", h[5] + 10 * k + 4, struct.pack("<I", other), where)
    plant("pointer without its relocation", h[5] + 10 * k, struct.pack("<IIH", *rel(k - 1)), where)
    # a table whose first function starts at a multiple of 256 begins with a 0 like an empty text (0x477664 was one); the case is made again where 0 stands and nobody has named anything
    f = next(f for f in sorted(g.functions) if f % 256 == 0 and f in g.defs); free = [v for v in range(d.lo[".rdata"] + 256, d.hi[".rdata"], 4) if v not in g.known and not any(img.read(v, 4))]
    v, w = [v for v in free if g.before(v) not in g.defs and g.before(v) not in g.lib and v >= g.before(v) + g.size.get(g.before(v), 0)][:2]
    keep = img.d; x = img.section(v); o = x[3] + v - x[1]; img.d = keep[:o] + struct.pack("<I", f) + keep[o + 4:]; t = d.target(v); img.d = keep; say("a table is no empty text", t[0] == f"data_{v:X}" and v not in d.strings)
    say("an empty text stays one", d.target(w)[0] == f"text_{w:X}"); say("the table 0x477664 leads to 0x37600", 0x477664 in d.rel and d.rel[0x477664][0] == g.defs[0x37600][0])
    say("a text right behind an object of src is a text, no table without an end", d.rel[0x4D8DD0][0] == "text_476924" and 0x476924 not in g.known)
    m = G.Game(img, [G.j("src", "fesl", "messengerservice.cpp")]); x = m.defs.get(0x771D74); say("a static that stands under its file in config/symbols is known at its address", bool(x) and x[2] and "brdcTag" in x[0])
    a = next(iter(sorted(d.rel))); gone = d.rel.pop(a); say("pointer left as a number: seen", any(x == a for x, _ in G.unlinked(d))); d.rel[a] = gone
    # an address nobody has a word for, where 0 stands: one that no known start gives away
    a = next(a for a in sorted(g.size) if d.block(a) == ".data" and a in d.seen and d.kind(a, ".data") == "n" and d.value(a) == 0 and a not in d.row and not d.told(a))
    v = next(v for v in range(d.lo[".bss"], d.hi[".bss"], 4) if v not in g.known and v - 4 not in g.known); x = img.section(a); o = x[3] + a - x[1]
    img.d = img.d[:o] + struct.pack("<I", v) + img.d[o + 4:]; e = G.Data(img, G.Game(img)); left = G.unlinked(e); say("address that no known start gives away: seen, and nothing else", [y[0] for y in left] == [a]) or print("     planted at", hex(a), "value", hex(v), "seen", [(hex(x), w) for x, w in left][:4])
    import verdict; return verdict.close(failed)
if __name__ == "__main__": sys.exit(main())
