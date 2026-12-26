"""Compile src/ with the XDK compiler and compare each function with the original XBE.

usage: python tools/check.py [-v] [-q] [--json FILE] [path/to/file.c ...] [function ...]
       python tools/check.py [-v] [-q] [--json FILE] --all      everything in src/; without a name and without --all nothing is done (exit code 2)

Every relocation is resolved to an original address and patched in, so a MATCH means every byte equals
the original, call targets and data addresses included. Names come from config/symbols.txt and
config/symbols/*.txt; names like sub_62510 or dword_6D7880 carry their own address. A literal (string,
float) has no name: it is looked up where the original points and its content must be the same there.

MATCH    identical
DIFF     different (or a reference that could not be verified: "unknown symbols")
PADDING  the function's own last bytes differ from the original (they look like alignment)
SHORT    identical as far as it goes, but the original function is longer
DUPLICATE the address already matched in another file
ALIAS    a second destructor made by the compiler that the linker folded into the first: named in config/aliases.csv and proved from the original (alias_faults).
         Not a match: the address and its bytes count once, under the first name
SHARED   a further copy of one __inline function of a header, sent out by another file that calls it: named in config/shared.csv and checked each time (settle_shared).
         Not a match: the address and its bytes count once, for the owner named there
NOADDR   no original address (an inlined helper the compiler also emitted)
"""
import csv, functools, hashlib, json, os, re, struct, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import slots
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FLAGS = ["/nologo", "/c", "/O2", "/G6", "/arch:SSE", "/Gy", "/GF", "/MT", "/W3", "/D_XBOX", "/DNDEBUG"]
j = lambda *a: os.path.join(ROOT, *a)
CACHE = os.environ.get("DECOMP_CACHE") or j("build")                        # shared by all snapshots: everything in it is named by its content
relative = lambda p: os.path.relpath(p, ROOT).replace(os.sep, "/")

def load_xbe():
    d = open(j("orig", "default.xbe"), "rb").read()
    u = lambda o: struct.unpack_from("<I", d, o)[0]
    base = u(0x104); secs = [struct.unpack_from("<5I", d, u(0x120) - base + i * 56) for i in range(u(0x11C))]
    def read(va, n):
        for _, sva, _, raw, rs in secs:
            if sva <= va and va + n <= sva + rs: return d[raw + va - sva: raw + va - sva + n]
        raise ValueError(hex(va))
    return read

def symbol_files():
    d = j("config", "symbols")
    return [j("config", "symbols.txt")] + ([os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith(".txt")] if os.path.isdir(d) else [])

CONFLICTS = []                                                              # filled by load_syms: names given two addresses
def load_syms(paths=None):
    s = {}; CONFLICTS.clear()
    for path in paths or symbol_files():
        for line in open(path):
            p = line.split("#")[0].split()
            if len(p) != 2: continue
            v = int(p[0], 16)
            if s.setdefault(p[1], v) != v: CONFLICTS.append(f"{p[1]}: {s[p[1]]:#x} and {v:#x} ({os.path.basename(path)})")
            m = AUTO.match(p[1])
            if m and int(m.group(1), 16) != v: CONFLICTS.append(f"{p[1]} says {int(m.group(1), 16):#x} but is given as {v:#x} ({os.path.basename(path)})")
    return s

def functions(path):
    d = open(path, "rb").read()
    _, ns, _, sp, nsym, opt, _ = struct.unpack_from("<HHIIIHH", d)
    strs = sp + nsym * 18; secs = []; syms = {}; i = 0
    for k in range(ns): secs.append(struct.unpack_from("<8s6IHHI", d, 20 + opt + k * 40))
    while i < nsym:
        n, v, sec, typ, cls, aux = struct.unpack_from("<8sIhHBB", d, sp + i * 18)
        if n[:4] == b"\0" * 4:
            o = strs + struct.unpack("<I", n[4:])[0]; n = d[o:d.index(b"\0", o)]
        syms[i] = (n.rstrip(b"\0").decode(), v, sec, typ, cls); i += 1 + aux
    for name, v, sec, typ, _ in list(syms.values()):
        if sec > 0 and typ == 0x20:
            _, _, _, rs, raw, rel, _, nr, _, _ = secs[sec - 1]
            stop = min([x[1] for x in syms.values() if x[2] == sec and x[3] == 0x20 and x[1] > v] + [rs])
            code = bytearray(d[raw + v: raw + stop]); rels = []
            for r in range(nr):
                a, si, t = struct.unpack_from("<IIH", d, rel + r * 10)
                if v <= a < stop: rels.append((a - v, syms[si], t))
            yield name.lstrip("_"), code, rels, sec, v, lambda n: d[secs[n - 1][4]:secs[n - 1][4] + secs[n - 1][3]] if secs[n - 1][4] else b""

AUTO = re.compile(r"^(?:sub|dword|word|byte|flt|dbl|off|unk|data)_([0-9A-Fa-f]{5,6})$")
def lookup(addr, name):
    """symbol files first; names like sub_62510 or dword_6D7880 carry their own address"""
    if name in addr: return addr[name]
    m = AUTO.match(name); return int(m.group(1), 16) if m else None

ALIGN = (0x90, 0xCC)
def strip_padding(code):
    """The compiler ends a section with nop / int 3 up to 16 bytes. Returns (code, padding)."""
    n = len(code)
    while n > 1 and code[n - 1] in ALIGN: n -= 1
    return code[:n], bytes(code[n:])

def link(name, code, rels, sec, start, content, va, addr, read):
    """Patch every relocation to its original address. Returns (code, padding, unresolved, references)."""
    code = bytearray(code); missing = []; refs = []; last = 0
    for off, (sname, sval, ssec, _, _), t in rels:
        s = sname.lstrip("_"); old = struct.unpack_from("<I", code, off)[0]; tgt = lookup(addr, s); kind = "name"
        if ssec == sec: tgt = va + sval - start; kind = "local"                 # label or jump table in this function
        elif tgt is None and ssec > 0 and t == 6:                               # literal: verified by content
            kind = "literal"
            try:
                tgt = (struct.unpack("<I", read(va + off, 4))[0] - old) & 0xFFFFFFFF; body = content(ssec)[sval:]
                if not body or read(tgt, len(body)) != bytes(body): tgt = None
            except ValueError: tgt = None
        if t not in (6, 0x14): tgt = None                                       # no other kind is expected: never guess
        last = max(last, off + 4)
        if tgt is None: missing.append(s); continue
        struct.pack_into("<I", code, off, (old + tgt - (va + off + 4 if t == 0x14 else 0)) & 0xFFFFFFFF)
        refs.append((off, kind, s, tgt, old, t))
    body, pad = strip_padding(code)
    if len(body) < last: body, pad = code[:last], bytes(code[last:])            # an address may end in 90 or CC
    return bytes(body), pad, missing, refs

def original_sizes(p=j("config", "functions.csv")):
    """{address: size}. Needed to notice a function that is cut short, so a missing list is an error, not an empty answer."""
    if not os.path.exists(p): sys.exit("INCOMPLETE: config/functions.csv is missing: truncated functions could not be detected")
    s = {int(r["address"], 16): int(r["size"]) for r in csv.DictReader(open(p)) if r["size"]}
    if len(s) < 10000: sys.exit("INCOMPLETE: config/functions.csv has too few functions")
    return s

def compare(name, body, pad, missing, va, read, sizes):
    orig = read(va, len(body)); same = sum(a == b for a, b in zip(body, orig)); first = next((i for i, (a, b) in enumerate(zip(body, orig)) if a != b), len(body))
    if body != orig or missing: return "DIFF", same, first
    end = va + len(body); room = -end % 16; after = read(end, room) if room else b""
    if len(pad) > room and read(end, len(pad)) != pad: return "PADDING", same, first      # more than alignment needs: these are bytes of the function
    if pad and pad[:room] != after and any(b not in ALIGN for b in after): return "PADDING", same, first
    size = sizes.get(va, 0)
    if size > len(body) and any(b not in ALIGN for b in read(end, size - len(body))): return "SHORT", same, first
    if not pad and any(b not in ALIGN for b in after) and end not in sizes: return "SHORT", same, first
    return "MATCH", same, first

def extra_flags(path):
    m = re.match(r"/\* flags: (.*?) \*/", open(path, encoding="latin1").readline()); return m.group(1).split() if m else []

def toolchain():
    xdk = json.load(open(j("config", "local.json")))["xdk"]; b = os.path.join(xdk, "bin")
    return xdk, dict(os.environ, INCLUDE=os.path.join(xdk, "include"), PATH=os.path.join(b, "vc71") + ";" + b + ";" + os.environ["PATH"])

def sources(only=()):
    out = []
    for dp, _, fs in os.walk(j("src")):
        for f in sorted(fs):
            path = os.path.join(dp, f)
            if f.endswith((".c", ".cpp")) and (not only or os.path.abspath(path).lower() in only): out.append(path)
    return out

def header_stamp():
    h = hashlib.sha256(" ".join(FLAGS).encode())
    for top in ("include", "src"):
        for dp, ds, fs in os.walk(j(top)):
            ds.sort()
            for f in sorted(fs):
                if f.endswith(".h"): h.update(f.encode()); h.update(open(os.path.join(dp, f), "rb").read())
    return h.hexdigest()

def put(tmp, dst):
    """rename into place; on Windows this is refused while another process reads the same finished file, which is as good"""
    for _ in range(50):
        try: os.replace(tmp, dst); return
        except PermissionError:
            if os.path.exists(dst): os.remove(tmp); return
            time.sleep(.05)
    raise PermissionError(dst)

READ_ = {}
def including(path):
    """(content, names after #include) of a file; read and searched again only when its time or size has changed. 342 files include the same 142 headers, 42 times each"""
    s = os.stat(path); k = s.st_mtime_ns, s.st_size, s.st_ino; have = READ_.get(path)
    if not have or have[0] != k or not have[3]:
        settled = time.time_ns() - s.st_mtime_ns > 2_000_000_000                      # two changes within one tick of the clock have the same time: a file is remembered only when its last change lies two seconds back
        b = open(path, "rb").read(); READ_[path] = have = k, b, re.findall(rb"^[ \t]*#[ \t]*include[ \t]*(.*)", b, re.M), settled
    return have[1:3]
def closure(path, seen=None):
    """contents of the project headers a file includes, directly or not. An include that is not a plain name counts as all headers."""
    seen = {} if seen is None else seen
    for m in including(path)[1]:
        q = re.match(rb'["<]([^">]+)[">]', m); name = q and q.group(1).decode("latin1")
        if not name: seen["*"] = header_stamp().encode(); continue
        for d in (os.path.dirname(path), j("include")):
            p = os.path.normpath(os.path.join(d, name))
            if os.path.exists(p):
                r = relative(p).lower()
                if r not in seen: seen[r] = b""; seen[r] = including(p)[0]; closure(p, seen)
                break
    return seen
@functools.lru_cache(None)
def compiler_stamp(xdk=None):
    """the compiler and the XDK headers by content, so that nothing made with others is reused"""
    xdk = xdk or toolchain()[0]; h = hashlib.sha256(); bins = [os.path.join(xdk, "bin", "vc71", f) for f in ("CL.Exe", "C1.Dll", "C1XX.Dll", "C2.Dll")]
    heads = sorted(os.path.join(dp, f) for dp, _, fs in os.walk(os.path.join(xdk, "include")) for f in fs)
    for p in [p for p in bins if os.path.exists(p)] + heads: h.update(os.path.relpath(p, xdk).lower().encode() + b"\0" + hashlib.sha256(open(p, "rb").read()).digest())
    return h.hexdigest()
@functools.lru_cache(4096)
def digest(content): return hashlib.sha256(content).digest()
def stamp_of(path): return hashlib.sha256((compiler_stamp() + " ".join(FLAGS) + relative(path).lower()).encode() + b"".join(k.encode() + b"\0" + digest(v) for k, v in sorted(closure(path).items())) + open(path, "rb").read()).hexdigest()

def count_first(paths):
    """what of these files will be compiled is counted before a place is asked for (slots.first)"""
    if not os.environ.get("DECOMP_SLOT"): slots.first([p for p in paths if not os.path.exists(os.path.join(CACHE, "obj", stamp_of(p)[:32] + ".obj"))])
def compile_all(paths, keep=True):
    """[(path, returncode, diagnostics, object path)]. Objects are cached by content under build/obj."""
    xdk, env = toolchain(); os.makedirs(os.path.join(CACHE, "obj"), exist_ok=True)
    def one(path):
        key = stamp_of(path)[:32]
        obj, log = os.path.join(CACHE, "obj", key + ".obj"), os.path.join(CACHE, "obj", key + ".log")
        if os.path.exists(obj) and os.path.exists(log): return path, 0, open(log).read(), obj
        tmp = f"{obj}.{os.getpid()}"
        r = subprocess.run([os.path.join(xdk, "bin", "vc71", "CL.Exe"), *FLAGS, *extra_flags(path), "/I" + j("include"), "/Fo" + tmp, path], env=env, capture_output=True, text=True)
        text = "\n".join(l for l in re.sub(re.escape(ROOT + os.sep), "", r.stdout + r.stderr, flags=re.I).splitlines() if ":" in l)
        if r.returncode: return path, r.returncode, text, None
        with open(tmp + ".log", "w") as f: f.write(text)
        put(tmp + ".log", log); put(tmp, obj); return path, 0, text, obj
    count_first(paths)
    with slots.gate("check"), ThreadPoolExecutor(4) as pool: return list(pool.map(one, paths))

ASM = re.compile(r"\b(__asm|_asm|__emit|_emit|__declspec\s*\(\s*naked)\b")
def header_asm(tops):
    out = []
    for top in tops:
        for dp, _, fs in os.walk(top):
            for f in fs:
                p = os.path.join(dp, f); r = os.path.relpath(p, ROOT).replace(os.sep, "/")
                if not f.endswith((".c", ".cpp")) and r != "include/cpu.h" and ASM.search(open(p, encoding="latin1").read()): out.append(("ASM", r, "inline assembly outside include/cpu.h"))
    return out
def aliases():
    p = j("config", "aliases.csv"); return list(csv.DictReader(open(p))) if os.path.exists(p) else []

DESTRUCTOR = re.compile(r"\?\?1(\w+)@@[UQ]AE@XZ$")                           # public, thiscall, no arguments
def alias_faults(e, body, refs, read, addr):
    """What is missing in the proof that the original's function at e["address"] is the destructor of two classes; an empty list is a proof. Equal bytes are not enough.
    The original has to show it for the second class, on one object of the function e["function"]:
      construct  a call of a constructor of that class for the object, in line with
      destroy    a call of the destructor of its base for the same object: the destructor made by the compiler, in line, with the exception state set to "nothing to clean up"
      cleanup    what the exception table of that function runs for the object: it passes the same address, unchanged, to e["address"]
    and the destructor itself only jumps to that same destructor of the base: no other object, no adjustment, nothing done besides."""
    try: import callconv as K
    except ImportError: return ["capstone is missing, so the original cannot be read"]
    X = K.X; out = []; num = lambda k: int(e[k], 16); va = num("address"); names = [DESTRUCTOR.match(e[k]) for k in ("first", "second")]
    if not all(names) or names[0].group(1) == names[1].group(1): return ["not the destructors of two classes with the convention of a method"]
    if [lookup(addr, e[k]) for k in ("first", "second")] != [va, va]: out.append("a name does not belong to the address")
    if len(body) != 5 or body[0] != 0xE9 or bytes(body) != read(va, 5): return out + ["more than a jump: the object may be adjusted, or something else is done"]
    base = va + 5 + struct.unpack("<i", body[1:])[0]; cls = names[1].group(1)
    if [(r[3], bool(DESTRUCTOR.match(r[2]))) for r in refs] != [(base, True)] or lookup(addr, refs[0][2]) != base: out.append("the jump does not lead to the destructor of a base class")
    o = K.Original(); f = num("function")
    if f not in o.sizes: return out + ["the function is not known"]
    ins = o.body(f); at = {i.address: k for k, i in enumerate(ins)}; reg = lambda i, n=0: i.reg_name(i.operands[n].reg) if len(i.operands) > n and i.operands[n].type == X.X86_OP_REG else ""
    imm = lambda i, n=0: i.operands[n].imm if len(i.operands) > n and i.operands[n].type == X.X86_OP_IMM else None; ends = lambda i: i.mnemonic.startswith(("j", "ret", "call"))
    # the frame: how far below ebp of the exception record esp stands when nothing is pushed
    k = next((k for k in range(min(4, len(ins) - 1)) if ins[k].mnemonic == ins[k + 1].mnemonic == "push" and imm(ins[k]) in (-1, 0xFFFFFFFF) and imm(ins[k + 1])), None)
    if k is None or any(i.mnemonic in ("push", "pop", "sub", "add") for i in ins[:k]): return out + ["the function has no exception record"]
    handler = imm(ins[k + 1]); frame = 12; written = set()
    size = next((i for i in ins[k:k + 8] if i.mnemonic == "sub" and reg(i) == "esp" and imm(i, 1) is not None), None)
    if size is None: return out + ["the size of the frame is not known"]
    frame += imm(size, 1)
    for i in ins[ins.index(size) + 1:]:
        if i.mnemonic == "push" and reg(i) in ("ebx", "esi", "edi", "ebp") and reg(i) not in written: frame += 4; written.add(reg(i))
        written |= {i.reg_name(r) for r in i.regs_access()[1]}
        if {"ebx", "esi", "edi", "ebp"} <= written: break
    def seen(call):
        """(target, the object in ecx relative to that ebp, constants written to the exception state) round a call. It begins behind the last jump or call, where nothing is pushed: the place of the state shows that this is right"""
        if at.get(call) is None or ins[at[call]].mnemonic != "call" or imm(ins[at[call]]) is None: return None, None, []
        k = at[call]; q = k
        while q and not ends(ins[q - 1]): q -= 1
        depth = 0; obj = None; states = []; target = imm(ins[k])
        for n, i in enumerate(ins[q:k + 16]):
            m = i.mnemonic; mem = next((x.mem for x in i.operands if x.type == X.X86_OP_MEM), None); esp = mem and mem.base and i.reg_name(mem.base) == "esp" and not mem.index
            if q + n == k: depth -= o.cleans(target); continue
            if q + n > k and ends(i): break
            if q + n < k and "ecx" in {i.reg_name(r) for r in i.regs_access()[1]}: obj = mem.disp - depth - frame if m == "lea" and esp else None
            if m == "mov" and esp and i.operands[0].type == X.X86_OP_MEM and mem.disp - depth - frame == -4: states.append(imm(i, 1))
            if m == "push": depth += 4
            elif m == "pop": depth -= 4
            elif m in ("sub", "add") and reg(i) == "esp" and imm(i, 1) is not None: depth += imm(i, 1) if m == "sub" else -imm(i, 1)
        return target, obj, states
    c, d = seen(num("construct")), seen(num("destroy")); made = {a for s, a in addr.items() if s.startswith(f"??0{cls}@@")}
    if c[0] not in made: out.append(f"construct is no call of a constructor of {cls}")
    if d[0] != base: out.append("destroy is no call of the destructor of the base")
    if None in (c[1], d[1]) or c[1] != d[1] or not c[2] or [s for s in d[2] if s not in (-1, 0xFFFFFFFF)] or not d[2]: out.append("construct and destroy are not shown to work on one object")
    # the exception table of that function
    try: h = read(handler, 5); info = struct.unpack("<I", h[1:])[0]; magic, count, table = struct.unpack("<3I", read(info, 12)); acts = [a for _, a in struct.iter_unpack("<iI", read(table, 8 * count))] if h[0] == 0xB8 and magic == 0x19930520 and count < 1000 else []
    except ValueError: acts = []
    if num("cleanup") not in acts: out.append("cleanup is not in the exception table of the function")
    q = read(num("cleanup"), 11); n, disp = (3, struct.unpack("<b", q[2:3])[0]) if q[:2] == b"\x8d\x4d" else (6, struct.unpack("<i", q[2:6])[0]) if q[:2] == b"\x8d\x8d" else (None, None)
    if n is None or q[n] != 0xE9 or num("cleanup") + n + 5 + struct.unpack("<i", q[n + 1:n + 5])[0] != va: out.append("cleanup does not pass its object unchanged to the address")
    elif disp != c[1]: out.append("cleanup works on another object")
    return out

def settle_aliases(rows, read, addr):
    """a proved second destructor is an ALIAS, not a DUPLICATE; the first name of the entry keeps the match, whatever file came first"""
    listed = {(int(e["address"], 16), e["second"]): e for e in aliases()}; proof = {}
    for r in [r for r in rows if r["status"] == "DUPLICATE"]:
        m = next((x for x in rows if x["address"] == r["address"] and x["status"] == "MATCH"), None); e = next((e for x in (r, m) if x for e in [listed.get((r["address"], x["name"]))] if e), None)
        if not e or {m["name"], r["name"]} not in ({e["first"], e["second"]}, {e["second"]}): continue
        s = r if r["name"] == e["second"] else m; key = (e["second"], bytes(s["code"]))
        if key not in proof: proof[key] = alias_faults(e, s["code"], s["refs"], read, addr)
        if proof[key]: r["why"] = proof[key]
        elif r["name"] == e["first"]: r["status"], m["status"] = "MATCH", "ALIAS"
        else: r["status"] = "ALIAS"
    return rows

def shared():
    p = j("config", "shared.csv"); return list(csv.DictReader(open(p))) if os.path.exists(p) else []

def selections(path):
    """{section: how the linker treats a second copy}. 1: an error, a function of its own; 2: any one is kept, an __inline function that was sent out"""
    d = open(path, "rb").read(); _, ns, _, sp, nsym, opt, _ = struct.unpack_from("<HHIIIHH", d); out = {}; i = 0
    while i < nsym:
        v, sec, typ, cls, aux = struct.unpack_from("<IhHBB", d, sp + i * 18 + 8)
        if 0 < sec <= ns and cls == 3 and aux and v == 0 and typ == 0 and sec not in out and struct.unpack_from("<I", d, 20 + opt + (sec - 1) * 40 + 36)[0] & 0x1000: out[sec] = d[sp + (i + 1) * 18 + 14]
        i += 1 + aux
    return out

@functools.lru_cache(None)
def bare_text(t):
    """a text without comments, strings and lines of the preprocessor"""
    return re.sub(r"(?m)^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", ";", re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', " ", t, flags=re.S))
def definitions(name, texts):
    """[(file, what stands in front of the name)] of every definition of the function in texts {file: text}; comments and strings do not count"""
    out = []; head = re.compile(r"\b" + re.escape(name) + r"\s*\((?:[^;{}()]|\([^()]*\))*\)\s*\{")
    for f, t in sorted(texts.items()):
        if name not in t: continue
        c = bare_text(t); done = 0
        for m in head.finditer(c): at = max(done, *(c.rfind(x, done, m.start()) + 1 for x in ";{}#")); out.append((f, c[at:m.start()].rsplit("\n\n", 1)[-1])); done = m.end()      # from the name back to the statement before it, not from every letter of the file forward
    return out

def project_texts():
    return {relative(os.path.join(dp, f)): open(os.path.join(dp, f), encoding="latin1").read() for top in ("include", "src") for dp, _, fs in os.walk(j(top)) for f in fs if f.endswith((".h", ".c", ".cpp"))}

def shared_faults(e, rows, entries, texts, read):
    """What forbids that several files send out the function of e; an empty list allows it. rows: everything compiled. That the original's caller saw the body cannot be read here: only that the place named calls the function;
    the reason is in the entry and in the remark at the definition, and a reviewer allows each function"""
    va, name = int(e["address"], 16), e["name"]; out = []; copies = [r for r in rows if r["address"] == va]
    if sum(int(x["address"], 16) == va or x["name"] == name for x in entries) != 1: out.append("more than one entry for the address or the name")
    if any(r["name"] == name and r["address"] != va for r in rows): out.append("the name also stands at another address")
    if any(r["name"] != name for r in copies): out.append("another name at the address")
    d = definitions(name, texts)
    if len(d) != 1: out.append(f"{len(d)} definitions: " + ", ".join(f for f, _ in d))
    elif d[0][0] != e["header"] or not e["header"].endswith(".h"): out.append(f"defined in {d[0][0]}, not in the header {e['header']}")
    elif not re.search(r"\b__inline\b", d[0][1]) or re.search(r"\bstatic\b", d[0][1]): out.append("the definition is not __inline, or static")
    for r in copies:
        if r["status"] not in ("MATCH", "DUPLICATE"): out.append(f"the copy in {r['file']} is {r['status']}")
        if r.get("selection") != 2: out.append(f"the copy in {r['file']} has COMDAT selection {r.get('selection')}, not 2")
    if sum(r["file"] == e["owner"] for r in copies) != 1: out.append(f"not one copy in the owner {e['owner']}")
    try: at = int(e["caller"], 16); q = read(at, 5); hit = q[0] == 0xE8 and (at + 5 + struct.unpack("<i", q[1:])[0]) & 0xFFFFFFFF == va
    except ValueError: hit = False
    if not hit: out.append(f"no call of the function at {e['caller']}")
    if not e["reason"].strip(): out.append("no reason")
    return out

def settle_shared(rows, read, texts=None):
    """copies of an __inline function that the project allows are SHARED, not DUPLICATE; the owner named in the entry keeps the match, whatever file came first"""
    entries = shared()
    for e in entries:
        copies = [r for r in rows if r["address"] == int(e["address"], 16)]
        if len(copies) < 2: continue            # judged whenever the address has a further copy, also if none of them is good
        texts = project_texts() if texts is None else texts; why = shared_faults(e, rows, entries, texts, read)
        for r in copies:
            if why:
                if r["status"] != "MATCH": r["why"] = why
            else: r["status"] = "MATCH" if r["file"] == e["owner"] else "SHARED"
    return rows

MADE = ("??_H@YGXPAXIHP6EPAX0@Z@Z",)
def settle_made(rows):
    """a function the compiler makes by itself in every file that needs it, named here one by one: further copies are SHARED, but only when every copy at the address has this name, COMDAT selection 2 and the bytes of the original"""
    for name in MADE:
        va = {r["address"] for r in rows if r["name"] == name} - {None}; copies = [r for r in rows if r["address"] in va]
        if len(va) == 1 and all(r["name"] == name and r["selection"] == 2 and r["status"] in ("MATCH", "DUPLICATE") for r in copies):
            for r in copies: r["status"] = "SHARED" if r["status"] == "DUPLICATE" else r["status"]
    return rows

def check_all(paths, want=()):
    read, addr, sizes = load_xbe(), load_syms(), original_sizes(); rows = []; seen = {}; objects = []
    problems = [("CONFLICT", "config/symbols", c) for c in CONFLICTS] + header_asm([j("include"), j("src")])
    for path, rc, text, obj in compile_all(paths):
        rel = os.path.relpath(path, ROOT).replace(os.sep, "/")
        if rc or "warning" in text: problems.append(("ERROR" if rc else "WARNING", rel, text or f"the compiler ended without a word, exit code {rc}"))
        if rc: continue
        objects.append((rel, obj)); sel = selections(obj)
        if ASM.search(open(path, encoding="latin1").read()): problems.append(("ASM", rel, "inline assembly outside include/cpu.h"))
        for name, code, rels, sec, start, content in functions(obj):
            if want and name not in want: continue
            va = lookup(addr, name); row = dict(file=rel, name=name, address=va, selection=sel.get(sec), size=0, same=0, first=0, missing=[], refs=[], status="NOADDR"); rows.append(row)
            if va is None: continue
            body, pad, missing, refs = link(name, code, rels, sec, start, content, va, addr, read)
            st, same, first = compare(name, body, pad, missing, va, read, sizes)
            if st == "MATCH":
                if va in seen: st = "DUPLICATE"
                else: seen[va] = rel
            row.update(status=st, size=len(body), same=same, first=first, missing=missing, refs=refs, sha=hashlib.sha256(body).hexdigest(), code=body)
    settle_aliases(rows, read, addr); settle_shared(rows, read); settle_made(rows)
    problems += [("DATA", rel, text) for rel, text in data_check(objects, addr, read)[0]]
    return rows, problems

def data_check(objects, addr, read):
    """Data that has an original address must hold the original's bytes, also a definition WITHOUT a value: it starts at 0. Code that refers to it by name matches either way.
    The object does not tell the length of a variable without a value, only the place of the next one: up to 7 bytes behind it may be filling, so it ends at the latest where the next known name begins."""
    out = []; checked = 0; known = set(addr.values()); own = lambda n: re.sub(r"^\?(\w+)@@3.*", r"\1", n).lstrip("_")       # ?name@@3HA: a variable of C++
    def start(va, n):
        """the first n bytes there; behind the filled part of a section the original is 0"""
        b = b""
        while len(b) < n:
            try: b += read(va + len(b), 1)
            except ValueError: break
        return b + bytes(n - len(b))
    for rel, obj in objects:
        d = open(obj, "rb").read(); _, ns, _, sp, nsym, opt, _ = struct.unpack_from("<HHIIIHH", d); strs = sp + nsym * 18; syms = {}; i = 0
        secs = [struct.unpack_from("<8s6IHHI", d, 20 + opt + k * 40) for k in range(ns)]
        while i < nsym:
            n, v, sec, typ, cls, aux = struct.unpack_from("<8sIhHBB", d, sp + i * 18)
            if n[:4] == b"\0" * 4: o = strs + struct.unpack("<I", n[4:])[0]; n = d[o:d.index(b"\0", o)]
            syms[i] = (n.rstrip(b"\0").decode(), v, sec, cls); i += 1 + aux
        known |= {lookup(addr, own(x[0])) for x in syms.values()} - {None}
        for name, v, sec, cls in syms.values():
            if sec == 0 and cls == 2 and v or sec > 0 and cls in (2, 3) and secs[sec - 1][9] & 0x80 and not name.startswith((".", "$")):       # no value: an external of C (v is its size) or a place in .bss
                va = lookup(addr, own(name))
                if va is None: continue
                size = v if sec == 0 else min([x[1] for x in syms.values() if x[2] == sec and x[1] > v] + [secs[sec - 1][3]]) - v
                size = min([size] + [x - va for x in known if va < x < va + size and x > va + size - 8]) if sec else size; checked += 1
                want = start(va, size); k = next((i for i, x in enumerate(want) if x), None)
                if k is not None: out.append((rel, f"{va:#x} {own(name)} ({size} bytes): has no value and starts at 0, the original's is not 0 at +{k:#x} ({want[k & ~3:(k & ~3) + 4].hex()})"))
                continue
            if sec <= 0 or cls not in (2, 3) or secs[sec - 1][9] & 0x20 or name.startswith((".", "$", "__real@", "??_C@")): continue
            _, _, _, rs, raw, rl, _, nr, _, fl = secs[sec - 1]; va = lookup(addr, own(name))
            if va is None or not raw or fl & 0x80: continue
            stop = min([x[1] for x in syms.values() if x[2] == sec and x[1] > v] + [rs]); body = bytearray(d[raw + v:raw + stop]); bad = None
            for r in range(nr):
                a, si, t = struct.unpack_from("<IIH", d, rl + r * 10)
                if not v <= a < stop: continue
                tgt = lookup(addr, syms[si][0].lstrip("_")); old = struct.unpack_from("<I", body, a - v)[0]
                if tgt is None and syms[si][2] > 0:                                                                                     # a string: by content
                    q = secs[syms[si][2] - 1]; lit = d[q[4] + syms[si][1]:q[4] + q[3]] if q[4] else b""
                    try: tgt = (struct.unpack("<I", read(va + a - v, 4))[0] - old) & 0xFFFFFFFF; tgt = tgt if lit and read(tgt, len(lit)) == lit else None
                    except ValueError: tgt = None
                if tgt is None or t != 6: bad = f"entry at +{a - v:#x} ({syms[si][0]}) could not be verified"; continue
                struct.pack_into("<I", body, a - v, (old + tgt) & 0xFFFFFFFF)
            try: want = read(va, len(body))
            except ValueError: want = b""
            while len(want) and len(body) > 1 and stop == rs and body[-1] == 0 and len(body) % 4: body = body[:-1]; want = want[:-1]    # section padding
            checked += 1
            if not bad and bytes(body) != want: k = next((i for i, (a, b) in enumerate(zip(body, want)) if a != b), 0); bad = f"differs from the original at +{k:#x}" if want else "the original has no initial value there"
            if bad: out.append((rel, f"{va:#x} {name.lstrip('_')} ({len(body)} bytes): {bad}"))
    return out, checked

def asked(a, doc, options, full=True):
    """the exit code when these arguments start nothing: the usage was asked for, an option is unknown, or (full) nothing is named and --all is not there. None: go on. Comes before anything is counted or compiled"""
    if "--help" in a or "-h" in a: print(doc); print("NOT PROCESSED: only the usage was asked for"); return 0
    odd = [x for x in a if x.startswith("-") and x not in options]; named = [x for x in a if not x.startswith("-")]
    if odd: print(f"NOT PROCESSED: unknown or unfinished option: {' '.join(odd)}; --help tells the usage"); return 2
    if full and bool(named) == ("--all" in a): print("NOT PROCESSED: " + ("--all and a name exclude each other" if named else "nothing is named; the full run is --all, --help tells the usage")); return 2
def main():
    args = sys.argv[1:]; verbose = "-v" in args; quiet = "-q" in args; out = None
    if "--json" in args: i = args.index("--json"); out = args[i + 1]; del args[i:i + 2]
    args = [a for a in args if a not in ("-v", "-q", "--all")]
    only = [os.path.abspath(a).lower() for a in args if a.endswith((".c", ".cpp"))]; want = [a for a in args if not a.endswith((".c", ".cpp"))]
    paths = sources(only); rows, problems = check_all(paths, want); have = {os.path.abspath(p).lower() for p in paths}
    lost = [f"no such source file: {a}" for a in args if a.endswith((".c", ".cpp")) and os.path.abspath(a).lower() not in have] + [f"no such function there: {n}" for n in want if n not in {r["name"] for r in rows}]
    for kind, rel, text in problems: print(f"{kind:8} {rel}\n{text}")
    ok = 0; read = load_xbe() if verbose else None
    for r in rows:
        ok += r["status"] == "MATCH"
        if r["status"] == "NOADDR": print(f"NOADDR   {r['name']}")
        elif r["status"] == "MATCH": quiet or print(f"MATCH    {r['address']:#08x} {r['name']} ({r['size']} bytes)")
        elif r["status"] == "ALIAS": print(f"ALIAS    {r['address']:#08x} {r['name']}: folded with another destructor, counted there")
        elif r["status"] == "SHARED": print(f"SHARED   {r['address']:#08x} {r['name']}: copy of an __inline function, counted for its owner")
        else:
            print(f"{r['status']:8} {r['address']:#08x} {r['name']} size {r['size']}, {r['same']} same, first diff +{r['first']:#x} {('unknown symbols ' + ','.join(r['missing'])) if r['missing'] else ''}")
            for w in r.get("why", ()): print(f"  stays {r['status']}: {w}")
            if verbose: print("  ours", r["code"].hex(" ")); print("  orig", read(r["address"], r["size"]).hex(" "))
    print(f"{ok}/{len(rows)} functions match")
    if out: json.dump([{k: v for k, v in r.items() if k != "code"} for r in rows], open(out, "w"))
    if lost: print(f"INCOMPLETE: NOT PROCESSED, {len(lost)} of {len(args)} asked for: " + "; ".join(lost)); return 2
    return 1 if ok != len(rows) or any(k != "WARNING" for k, _, _ in problems) else 0
if __name__ == "__main__":
    a = sys.argv[1:]; k = a.index("--json") if "--json" in a[:-1] else len(a); end = asked(a[:k] + a[k + 2:], __doc__, ("-v", "-q", "--all"))
    if end is not None: sys.exit(end)
    count_first(sources([os.path.abspath(a).lower() for a in sys.argv[1:] if a.endswith((".c", ".cpp"))])); slots.take("check"); sys.exit(main())
