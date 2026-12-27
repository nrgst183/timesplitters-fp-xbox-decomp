"""Prove which XDK library functions are in the XBE, byte for byte.

Every code section of every library object is searched for in the XBE. Bytes covered by a
relocation are solved instead of compared, and each solved address must agree with where
that symbol was placed elsewhere. Writes build/lib_symbols.txt and build/lib_report.txt.
"""
import bisect, collections, json, os, struct, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
j = lambda *a: os.path.join(ROOT, *a)
# d3dx8, dmusic, xacteng, uix, libcp(mt), xperf and xkbd were tried: only a few tiny look-alike functions matched
LIBS = "libcmt libc xapilib d3d8 xgraphics dsound xonlines xnets xnet xvoice xmv".split()
OWN = {b"D3D", b"XGRPH", b"DSOUND", b"XONLINE", b"XNET", b"XMV", b"XPP", b"DOLBY", b"XON_RD"}
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import slots; slots.take("check")
xdk = json.load(open(j("config", "local.json")))["xdk"]
d = open(j("orig", "default.xbe"), "rb").read(); u = lambda o: struct.unpack_from("<I", d, o)[0]
base = u(0x104); secs = []
for i in range(u(0x11C)):
    f, va, vs, raw, rs, nm = struct.unpack_from("<6I", d, u(0x120) - base + i * 56)
    n = d[nm - base:d.index(b"\0", nm - base)].decode()
    secs.append((n, va, rs, d[raw:raw + rs]))
scan = [s for s in secs if s[0] in (".text", "D3D", "XGRPH", "DSOUND", "XONLINE", "XNET", "XMV", "XPP", "DOLBY", "XON_RD")]
def at(va, n):
    for _, sva, rs, b in secs:
        if sva <= va and va + n <= sva + rs: return b[va - sva:va - sva + n]

class Sec: pass
def parse(o, lib, member, out, stats):
    if len(o) < 20: return
    m, ns, _, sp, nsym, opt, _ = struct.unpack_from("<HHIIIHH", o)
    if m == 0 and ns == 0xFFFF:
        stats["ltcg" if len(o) > 200 else "import"] += 1; return
    if m != 0x14C: return
    strs = sp + nsym * 18; sh = [struct.unpack_from("<8s6IHHI", o, 20 + opt + k * 40) for k in range(ns)]; sy = {}; i = 0
    while i < nsym:
        n, v, sec, typ, cls, aux = struct.unpack_from("<8sIhHBB", o, sp + i * 18)
        if n[:4] == b"\0" * 4:
            q = strs + struct.unpack("<I", n[4:])[0]; n = o[q:o.index(b"\0", q)]
        nm = n.rstrip(b"\0").decode("latin1"); sy[i] = (nm if cls == 2 else f"{lib}:{member}:{sec}:{nm}", v, sec, typ, cls, nm); i += 1 + aux
    for k, h in enumerate(sh):
        rs, raw, rel, nr, fl = h[3], h[4], h[5], h[7], h[9]
        if fl & 0x80 or not rs or not raw or not (fl & 0x20 or h[0].rstrip(b"\0").split(b"$")[0] in OWN): continue
        s = Sec(); s.lib = lib; s.member = member; s.code = o[raw:raw + rs]; s.rels = []; s.va = None
        s.syms = [(x[0], x[1], x[3], x[4], x[5]) for x in sy.values() if x[2] == k + 1]
        mask = bytearray(b"\1" * rs)
        for r in range(nr):
            a, si, t = struct.unpack_from("<IIH", o, rel + r * 10)
            if t in (6, 0x14, 7) and a + 4 <= rs:
                mask[a:a + 4] = b"\0" * 4; s.rels.append((a, sy[si][0], sy[si][1], sy[si][2] == 0, t))
        s.mask = mask; best = (0, 0); st = None
        for p in range(rs + 1):
            if p < rs and mask[p]: st = p if st is None else st
            elif st is not None:
                best = max(best, (p - st, st)); st = None
        s.run = best; s.lit = sum(mask); out.append(s)

def members(path):
    b = open(path, "rb").read(); p = 8; ln = b""
    while p + 60 <= len(b):
        n = b[p:p + 16].decode("latin1").rstrip(); sz = int(b[p + 48:p + 58]); c = b[p + 60:p + 60 + sz]
        if n == "//": ln = c
        elif n != "/":
            if n[0] == "/" and n[1:].isdigit():
                q = int(n[1:]); n = ln[q:].split(b"\0")[0].split(b"\n")[0].decode("latin1")
            yield os.path.basename(n.rstrip("/").replace("\\", "/")), c
        p += 60 + sz + (sz & 1)

def fits(s, va):
    b = at(va, len(s.code))
    return b is not None and all(x == y or not m for x, y, m in zip(b, s.code, s.mask))
def targets(s, va):
    b = at(va, len(s.code))
    for a, nm, sv, ext, t in s.rels:
        if t == 7: continue
        v = struct.unpack_from("<I", b, a)[0] - struct.unpack_from("<I", s.code, a)[0]
        if t == 0x14: v += va + a + 4
        yield nm, v & 0xFFFFFFFF

allsecs = []; per = {}
for lib in LIBS:
    p = os.path.join(xdk, "lib", lib + ".lib")
    if not os.path.exists(p): raise SystemExit(f"INCOMPLETE: {lib}.lib is missing from the XDK")
    st = per[lib] = collections.Counter(); n0 = len(allsecs)
    for m, c in members(p): parse(c, lib, m, allsecs, st)
    st["secs"] = len(allsecs) - n0
addr = {}; conflicts = []
def place(s, va):
    s.va = va
    for nm, v, *_ in s.syms: addr.setdefault(nm, va + v)
    for nm, v in targets(s, va):
        if addr.setdefault(nm, v) != v: conflicts.append((s, nm, v, addr[nm]))
ambiguous = 0
for s in allsecs:                      # pass 1: long and unique
    n, st = s.run
    if n < 10 or s.lit < 16: continue
    pat = s.code[st:st + n]; hits = []
    for _, sva, _, b in scan:
        p = b.find(pat)
        while p >= 0 and len(hits) < 3:
            if fits(s, sva + p - st): hits.append(sva + p - st)
            p = b.find(pat, p + 1)
    if len(hits) == 1: place(s, hits[0])
    elif hits: ambiguous += 1
changed = True
while changed:                         # pass 2: follow references to short/ambiguous ones
    changed = False
    for s in allsecs:
        if s.va is None:
            for nm, v, typ, cls, _ in s.syms:
                if nm in addr and (typ == 0x20 or cls == 2) and fits(s, addr[nm] - v):
                    place(s, addr[nm] - v); changed = True; break
bad = {id(c[0]) for c in conflicts}
import sdk; sdk.label("being made")                                                  # whoever runs this, the names say for which SDK they are
with open(j("build", "lib_symbols.txt"), "w") as f:
    seen = set()
    for s in sorted((s for s in allsecs if s.va is not None), key=lambda s: s.va):
        for nm, v, typ, cls, plain in s.syms:
            if (typ == 0x20 or cls == 2) and (s.va + v, plain) not in seen:
                seen.add((s.va + v, plain)); f.write(f"{s.va + v:#08x} {plain} {s.lib}:{s.member} {len(s.code)}{' CONFLICT' if id(s) in bad else ''}\n")
rep = []
rep.append("library      code-secs  placed  conflicts  ltcg-objs")
for lib, st in per.items():
    m = [s for s in allsecs if s.lib == lib]; rep.append(f"{lib:12} {st['secs']:9} {sum(s.va is not None for s in m):7} {sum(id(s) in bad for s in m):10} {st['ltcg']:10}")
rep.append("\nXBE section   bytes   covered by library code   uncovered runs >= 32 bytes")
iv = sorted((s.va, s.va + len(s.code)) for s in allsecs if s.va is not None)
for n, va, rs, b in scan:
    cov = bytearray(rs)
    for a, e in iv:
        if a < va + rs and e > va:
            x, y = max(a, va) - va, min(e, va + rs) - va; cov[x:y] = b"\1" * (y - x)
    for i in range(rs):
        if not cov[i] and b[i] in (0x90, 0xCC, 0): cov[i] = 2
    gaps = []; st = None
    for i in range(rs + 1):
        if i < rs and cov[i] == 0: st = i if st is None else st
        elif i == rs or cov[i] == 1:
            if st is not None and i - st >= 32: gaps.append((va + st, i - st))
            st = None
    c = cov.count(1); z = cov.count(0); rep.append(f"{n:10} {rs:8} {c:8} ({100*c/rs:5.1f}%)  not explained {z:7}  gaps {len(gaps)} largest {sorted(gaps, key=lambda g: -g[1])[:3] and [(hex(a), l) for a, l in sorted(gaps, key=lambda g: -g[1])[:3]]}")
rep.append(f"\nambiguous in pass 1: {ambiguous}; address conflicts: {len(conflicts)}")
for s, nm, v, o in conflicts[:15]: rep.append(f"  {s.lib}:{s.member} @{s.va:#x} {nm} {v:#x} vs {o:#x}")
open(j("build", "lib_report.txt"), "w").write("\n".join(rep)); print("\n".join(rep)); import verdict
# names that two objects of the libraries put at two places. lib_symbols.txt marks them CONFLICT and every reader leaves such a line out, so none of them says anything about a function. Seen in retail with these libraries; a further one counts
KNOWN = {("__woutput", 0x3CB59D), ("__wcsicmp", 0x3CA928), ("??_C@_0M@EKAMBPKE@1?400?45849?41?$AA@", 0x4035F8), ("?Stop@CMcpxBuffer@DirectSound@@QAEJK@Z", 0x40B3C3), ("?CreateSoundStream@CDirectSound@DirectSound@@QAGJPBU_DSSTREAMDESC@@PAPAUIDirectSoundStream@@PAUIUnknown@@@Z", 0x409121),
         ("?CreateSoundBuffer@CDirectSound@DirectSound@@QAGJPBU_DSBUFFERDESC@@PAPAUIDirectSoundBuffer@@PAUIUnknown@@@Z", 0x4091BD), ("?ASN1BEREncCharString@@YGHPAUASN1encoding_s@@KKPAD@Z", 0x43052D), ("_IDirectSoundStream_FlushEx@16", 0x4074EC), ("__imp__MmQueryAllocationSize@4", 0x47579C)}
new = [(nm, v) for _, nm, v, _ in conflicts if (nm, v) not in KNOWN]; print(f"conflicts that are not on the list: {len(new)}", *(f"{n} {v:#x}" for n, v in new)); sdk.label("not decided: conflicts" if new else "another SDK" if sdk.odd(xdk) else sdk.NAME); sys.exit(verdict.close(len(new)))
