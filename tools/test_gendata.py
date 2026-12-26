"""The generated object, laid out at the original addresses, gives the original's bytes; a planted wrong byte, a wrong pointer (its distance, its symbol, one that is gone)
and a pointer left as a number are seen. Needs orig/default.xbe and the objects of src/ (tools/check.py --all). usage: python tools/test_gendata.py [DIR]"""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gendata as G

def main():
    out = sys.argv[1] if len(sys.argv) > 1 else G.j("build", "link"); os.makedirs(out, exist_ok=True); good = os.path.join(out, "gamedata_test.obj"); bad = os.path.join(out, "gamedata_bad.obj")
    img = G.Image(); g = G.Game(img); d = G.Data(img, g); d.write(good); whole = open(good, "rb").read(); h = G.coff(good)[0][0]; failed = 0
    def say(what, ok): nonlocal failed; failed += not ok; print("ok  " if ok else "FAIL", what)
    say("laid out at the original addresses it equals the original", G.verify(good, d) == [])
    say("every pointer of the table is a relocation, no other", sum(1 for a in d.rel if d.block(a) == ".data") == h[7] and len(d.rel) == sum(x[1].startswith("pointer") for x in d.words))
    def plant(what, at, data, where):
        b = bytearray(whole); b[at:at + len(data)] = data; open(bad, "wb").write(b); r = G.verify(bad, d); say(f"{what}: seen", bool(r) and any(where <= a < where + 4 for a, _ in r))
    a = next(a for a in sorted(g.size) if d.block(a) == ".data" and a in d.seen and not any(x in d.rel for x in range(a, a + 4)) and any(img.read(a, 4)))
    o = h[4] + a - d.lo[".data"]; plant("wrong byte", o, bytes([whole[o] ^ 1]), a)
    rel = lambda k: struct.unpack_from("<IIH", whole, h[5] + 10 * k)
    k = h[7] // 2; off, sym, _ = rel(k); where = d.lo[".data"] + off; o = h[4] + off
    plant("pointer 4 bytes beside its place", o, struct.pack("<I", struct.unpack_from("<I", whole, o)[0] + 4), where)
    other = next(rel(i)[1] for i in range(h[7]) if rel(i)[1] != sym); plant("pointer to another symbol", h[5] + 10 * k + 4, struct.pack("<I", other), where)
    plant("pointer without its relocation", h[5] + 10 * k, struct.pack("<IIH", *rel(k - 1)), where)
    a = next(iter(sorted(d.rel))); gone = d.rel.pop(a); say("pointer left as a number: seen", any(x == a for x, _ in G.unlinked(d))); d.rel[a] = gone
    # an address nobody has a word for, where 0 stands: one that no known start gives away
    a = next(a for a in sorted(g.size) if d.block(a) == ".data" and a in d.seen and d.kind(a, ".data") == "n" and d.value(a) == 0 and a not in d.row and not d.told(a))
    v = next(v for v in range(d.lo[".bss"], d.hi[".bss"], 4) if v not in g.known and v - 4 not in g.known); x = img.section(a); o = x[3] + a - x[1]
    img.d = img.d[:o] + struct.pack("<I", v) + img.d[o + 4:]; e = G.Data(img, G.Game(img)); left = G.unlinked(e); say("address that no known start gives away: seen, and nothing else", [y[0] for y in left] == [a]) or print("     planted at", hex(a), "value", hex(v), "seen", [(hex(x), w) for x, w in left][:4])
    return bool(failed)
if __name__ == "__main__": sys.exit(main())
