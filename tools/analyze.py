"""Static checks over the whole source tree, from clang's view of it (types, layouts, declarations).

usage: python tools/analyze.py [--json FILE] [--all] [--only CODE,...] [file.c ...]

The original compiler decides whether code matches; clang only reads the source. Codes:
  ODR       a type name whose definitions differ in size or field offsets/types between files
  MULTI     a type defined in more than one place, identically (one edit away from ODR)
  ABI       the original compiler lays a type out differently from clang
  SIG       one function declared with incompatible conventions, argument counts, float/int or sizes
  SIGTYPE   as SIG, but one side ignores the result (declared void)
  SIGRET    results of different width (32 bits, 64 bits, a structure)
  SIGSIGN   a result or a narrow argument differs in sign or width: the compiler extends or compares it differently
  GSIGN     one global declared both signed and unsigned
  GTYPE     one global declared with types of different size or kind
  GNAME     one address with several global names
  GADDR     one name with several addresses
  OVERLAP   a global that runs into the next one, or a global that lies inside another
  ALLOC     an allocation whose constant size is not a multiple of the type it is stored as, also allowing for rounding up to 16 bytes:
            126 of the 138 constant sizes above 64 in the original are multiples of 16
  PTRDIFF   subtraction of pointers to elements whose size is not a power of two (differs between compilers)
  UNINIT RETURN IMPLICIT BOUNDS ARGS   the clang diagnostics worth reading
  RESULT FLOATARG MOREARGS   a declaration that the original's code contradicts (tools/callconv.py)
  INCOMPLETE  something could not be checked (missing file, compiler failure, unreadable result). Never a pass: exit code 2
"""
import collections, hashlib, json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check as C
ROOT, j = C.ROOT, C.j
DIAG = {"uninitialized": "UNINIT", "sometimes-uninitialized": "UNINIT", "conditional-uninitialized": None, "return-type": "RETURN", "implicit-function-declaration": "IMPLICIT",
        "array-bounds": "BOUNDS", "array-bounds-pointer-arithmetic": "BOUNDS", "deprecated-non-prototype": None, "strict-prototypes": None, "implicit-int": "IMPLICIT"}
ALLOCATORS = {0x3DFA0: 0, 0x3E0B0: 1, 0x3E970: 0}          # address: index of the size argument
FOLDED = {0x389B0, 0x35DE70}                                # the linker merged many functions here: signatures legitimately differ

def clang():
    c = json.load(open(j("config", "local.json"))); return c.get("clang") or sys.exit("INCOMPLETE: config/local.json does not name clang"), c["xdk"]

def flags(path, xdk):
    f = ["-target", "i686-pc-windows-msvc", "-fms-compatibility-version=13.10", "-fms-extensions", "-fno-spell-checking", "-nostdinc", "-isystem", xdk + "/include", "-I" + j("include"),
         "-D_XBOX", "-DNDEBUG", "-D_X86_", "-D_M_IX86=600", "-fsyntax-only", "-ferror-limit=0", "-fasm-blocks"]
    if "/ML" not in C.FLAGS + C.extra_flags(path): f.append("-D_MT")      # as the compiler defines it
    return f + (["-x", "c++", "-std=c++98"] if path.endswith(".cpp") else ["-std=gnu89", "-Wno-error=implicit-function-declaration", "-Wno-error=int-conversion", "-Wno-error=incompatible-pointer-types", "-Wno-error=implicit-int"])

def rel(p):
    """relative to the project; the path itself if it is on another drive"""
    try: return os.path.relpath(p, ROOT).replace(os.sep, "/") if p else ""
    except ValueError: return os.path.abspath(p).replace(os.sep, "/")

def layouts(text):
    """{name: (size, align, ((offset, type, field), ...))} from -fdump-record-layouts"""
    out = {}
    for block in text.split("*** Dumping AST Record Layout")[1:]:
        lines = block.strip("\n").splitlines(); m = re.match(r"\s*0 \| (?:struct |class |union )?(.*?)(?: \(empty\))?$", lines[0])
        if not m: continue
        fields = []; size = align = 0
        for l in lines[1:]:
            k = re.match(r"\s*(\d+)(?::(\d+)-\d+)? \|(\s+)(.*)$", l); z = re.search(r"\[sizeof=(\d+),.*?align=(\d+)", l)
            if z: size, align = int(z.group(1)), int(z.group(2)); break
            if k and len(k.group(3)) == 3: fields.append((int(k.group(1)), -1 if k.group(2) is None else int(k.group(2)), k.group(4)))
        out[m.group(1)] = (size, align, tuple(fields))
    return out

def analyse(path):
    cc, xdk = clang(); f = flags(path, xdk)
    run = lambda extra: subprocess.run([cc, *f, *extra, path], capture_output=True, text=True, errors="replace")
    dump = run(["-w", "-Xclang", "-fdump-record-layouts-complete"]); lay = layouts(dump.stdout)
    diag = run(["-Wno-everything", "-Wuninitialized", "-Wsometimes-uninitialized", "-Wreturn-type", "-Warray-bounds", "-Warray-bounds-pointer-arithmetic", "-Wimplicit-function-declaration", "-Wimplicit-int"]).stderr
    ast = run(["-w", "-Xclang", "-ast-dump=json"]).stdout
    unit = dict(file=rel(path), layouts=lay, records=[], functions=[], variables=[], findings=[], errors=[], typedefs={}, enums=[], tags={})
    if dump.returncode not in (0, 1) or dump.returncode and not re.search(r": (?:fatal )?error: ", dump.stderr): unit["errors"].append(f"clang ended with code {dump.returncode} while listing layouts")
    for l in diag.splitlines():
        m = re.match(r"(.*?):(\d+):\d+: (warning|error|fatal error): (.*?)(?: \[-W([\w-]+?)(?:,.*)?\])?$", l)
        if not m: continue
        if m.group(3) != "warning" and re.search(r"conflicting types for '_Interlocked", m.group(4)) and "winbase.h" in m.group(1): continue   # clang's builtin against the XDK's prototype: harmless
        if m.group(3) != "warning": unit["errors"].append(f"{rel(m.group(1))}:{m.group(2)}: {m.group(4)}"); continue
        code = DIAG.get(m.group(5), "ARGS")
        if code: unit["findings"].append((code, f"{rel(m.group(1))}:{m.group(2)}", m.group(4)))
    try: tree = json.loads(ast)
    except ValueError: unit["errors"].append("no syntax tree"); return unit
    here = [None, 0]; unnamed = {}
    def loc(o):
        if not isinstance(o, dict): return
        for k in ("spellingLoc", "expansionLoc"):
            if k in o: loc(o[k])
        if "file" in o: here[0] = o["file"]
        if "line" in o: here[1] = o["line"]
    qt = lambda n: (n.get("type", {}).get("desugaredQualType") or n.get("type", {}).get("qualType", ""))
    def record_of(t):
        m = re.match(r"(?:const |volatile )*(?:struct |class |union )?(\w+) ?\*$", t); return m.group(1) if m and m.group(1) in lay else None
    def visit(n, depth, fn):
        loc(n.get("loc")); at = (here[0], here[1]); r = n.get("range", {}); loc(r.get("begin")); loc(r.get("end")); k = n.get("kind"); where = f"{rel(at[0])}:{at[1]}"
        ours = at[0] and not os.path.isabs(rel(at[0])) and not rel(at[0]).startswith("..")
        if k in ("RecordDecl", "CXXRecordDecl") and not n.get("name") and at[0]:                   # typedef struct { ... } X: clang names the layout by its place
            end = f"{os.path.basename(at[0]).lower()}:{at[1]}:{n.get('loc', {}).get('col', n.get('loc', {}).get('expansionLoc', {}).get('col'))})"; unnamed[n["id"]] = next((x for x in lay if x.lower().endswith(end) and "unnamed" in x), None)
        if k == "TypedefDecl":
            own = next((c["decl"]["id"] for c in n.get("inner", []) if c.get("isTagOwned") and "decl" in c), None)
            if unnamed.get(own): lay[n["name"]] = lay[unnamed[own]]; ours and unit["records"].append((n["name"], where))
        if k == "LinkageSpecDecl": depth = 0                                   # extern "C" { ... } is still file level
        local = ours and depth > 1 and (k == "FunctionDecl" or k == "VarDecl" and n.get("storageClass") == "extern")
        if local and k == "VarDecl": unit["variables"].append((n["name"], qt(n), "extern", False, where, n.get("mangledName", n["name"])))
        if local and k == "FunctionDecl" and not n.get("isImplicit"): unit["functions"].append((n["name"], qt(n), n.get("storageClass", ""), False, where, n.get("mangledName", n["name"])))
        if ours and depth == 1:
            if k in ("RecordDecl", "CXXRecordDecl") and n.get("completeDefinition") and n.get("name"): unit["records"].append((n["name"], where)); unit["tags"][n["name"]] = n.get("tagUsed", "struct") + " "
            elif k == "EnumDecl": unit["enums"].append(n.get("name") or "")
            elif k == "TypedefDecl" and '"EnumDecl"' in json.dumps(n.get("inner", [])[:1]): unit["enums"].append(n["name"])
            elif k == "TypedefDecl" and n.get("name") not in lay: unit["typedefs"][n["name"]] = qt(n)
            elif k == "TypedefDecl" and n.get("name") in lay and not any(x[0] == n["name"] for x in unit["records"]) and "struct " + n["name"] == n.get("type", {}).get("qualType"): unit["records"].append((n["name"], where))
            elif k == "VarDecl": unit["variables"].append((n["name"], qt(n), n.get("storageClass", ""), "init" in n, where, n.get("mangledName", n["name"])))
            elif k == "FunctionDecl" and not n.get("isImplicit"):
                body = any(c.get("kind") == "CompoundStmt" for c in n.get("inner", []))
                unit["functions"].append((n["name"], qt(n), n.get("storageClass", ""), body, where, n.get("mangledName", n["name"])))
        if k == "CXXMethodDecl" and ours and not n.get("isImplicit"): unit["functions"].append((n["name"], qt(n), "method", False, where, n.get("mangledName", n["name"])))
        if k == "BinaryOperator" and n.get("opcode") == "-" and ours:
            t = [x for x in (qt(c) for c in n.get("inner", [])) if x.endswith("*")]
            if len(t) == 2:
                e = record_of(t[0]); s = lay[e][0] if e else 0
                if s and s & (s - 1): unit["findings"].append(("PTRDIFF", where, f"elements of {e} are {s} bytes"))
        if ours and (k == "VarDecl" or k == "BinaryOperator" and n.get("opcode") == "="):
            t = record_of(qt(n)); x = n.get("inner", [])[-1] if n.get("inner") else None
            while x and x.get("kind") in ("ImplicitCastExpr", "CStyleCastExpr", "ParenExpr") and x.get("inner"): t = record_of(qt(x)) or t; x = x["inner"][-1]
            if t and x and x.get("kind") == "CallExpr":
                a = x.get("inner", []); c = a[0] if a else {}
                while c.get("inner"): c = c["inner"][0]
                unit.setdefault("allocs", []).append((c.get("referencedDecl", {}).get("name", ""), [y.get("value") if y.get("kind") == "IntegerLiteral" else None for y in a[1:]], t, lay[t][0], where))
        for c in n.get("inner", []): 
            if isinstance(c, dict): visit(c, depth + 1, fn)
    sys.setrecursionlimit(20000); visit(tree, 0, None)
    return unit

def units(paths):
    stamp = hashlib.sha256(open(os.path.abspath(__file__), "rb").read() + hashlib.sha256(open(clang()[0], "rb").read()).digest()).hexdigest(); os.makedirs(os.path.join(C.CACHE, "ast"), exist_ok=True)
    def one(p):
        if not os.path.exists(p): return dict(file=rel(p), layouts={}, records=[], functions=[], variables=[], findings=[], errors=["the file disappeared during the check"], typedefs={})
        c = os.path.join(C.CACHE, "ast", hashlib.sha256((stamp + C.stamp_of(p)).encode()).hexdigest()[:32] + ".json")
        if os.path.exists(c): return json.load(open(c))
        u = analyse(p); u["layouts"] = {k: v for k, v in u["layouts"].items() if not k.startswith(("_", "tag", "("))}
        with open(c + f".{os.getpid()}", "w") as f: json.dump(u, f)
        C.put(c + f".{os.getpid()}", c); return json.load(open(c))
    with ThreadPoolExecutor(6) as pool: us = list(pool.map(one, paths))
    for u in us: ENUMS.update(u.get("enums", []))
    return us

SCALAR = {"char": 1, "signed char": 1, "unsigned char": 1, "bool": 1, "short": 2, "unsigned short": 2, "wchar_t": 2, "int": 4, "unsigned int": 4, "long": 4, "unsigned long": 4, "float": 4, "double": 8, "long long": 8, "unsigned long long": 8, "__int64": 8}
ENUMS = set()                                                                  # names of enumerations, filled by units()
def shape(t, lay, td=None):
    """(size or None, kind) of a type: kind is int, float, ptr, func or a record name"""
    if td:
        if t.startswith("enum "): return 4, "int"
        for _ in range(4):
            m = re.match(r"((?:const |volatile |struct )*)(\w+)(.*)$", t)
            if not m or m.group(2) not in td: break
            u = td[m.group(2)]; t = u if not m.group(3).strip() else ("void *" if m.group(3).strip().startswith("*") else u + m.group(3))
    t = re.sub(r"\b(const|volatile|struct|class|union|enum)\b ?", "", t).strip(); dims = 1; m = re.search(r"((?:\[\d*\])+)$", t)
    if m:
        if "(*" in t: return None, "ptr"
        base, kind = shape(t[:m.start()].strip(), lay)
        for d in re.findall(r"\[(\d*)\]", m.group(1)): dims = None if d == "" or dims is None else dims * int(d)
        return (base * dims if base and dims is not None else None), kind + "[]"
    if "(*" in t or t.endswith("*"): return 4, "ptr"
    if t in SCALAR: return SCALAR[t], "float" if t in ("float", "double") else "int"
    if t in lay: return lay[t][0], t
    if t in ENUMS: return 4, "int"
    return None, t

def signature(q, lay):
    """(convention, return, args or None when unprototyped, variadic)"""
    conv = re.search(r"__attribute__\(\((\w+)\)\)", q); q = re.sub(r"\s*__attribute__\(\(\w+\)\)", "", q); i = len(q) - 1; d = 0
    while i >= 0:
        d += (q[i] == ")") - (q[i] == "(")
        if d == 0 and q[i] == "(": break
        i -= 1
    ret, inner = q[:i].strip(), q[i + 1:q.rindex(")")]; args = []; cur = ""; d = 0
    for ch in inner + ",":
        if ch == "," and d == 0: args.append(cur.strip()); cur = ""; continue
        d += (ch in "([") - (ch in ")]"); cur += ch
    if inner == "": args = None
    elif inner == "void": args = []
    var = bool(args) and args[-1] == "..."
    return conv.group(1) if conv else "cdecl", ret, args[:-1] if var else args, var

def abi(t, lay, td=None):
    if t == "void": return "void"
    s, k = shape(t, lay, td); return "float" if k == "float" and s == 4 else "double" if k == "float" else f"rec{s}" if k not in ("int", "ptr") and not k.endswith("[]") else "word" if (s or 4) <= 4 or k.endswith("[]") else "qword"

def grain(t, lay, td=None):
    """s8 u8 s16 u16 s32 u32 for an integer type, else None"""
    s, k = shape(t, lay, td)
    if k != "int" or s not in (1, 2, 4): return None
    for _ in range(4):
        m = re.match(r"((?:const |volatile )*)(\w+)$", t)
        if td and m and m.group(2) in td: t = td[m.group(2)]
        else: break
    t = re.sub(r"\b(const|volatile) ?", "", t).strip(); return None if t.startswith("enum") or t in ENUMS or t == "bool" else ("u" if t.startswith("unsigned") or t == "wchar_t" else "s") + str(s * 8)

def tree_checks(us, addr):
    out = []                                                       # members: each thing that takes part in the conflict, also what the text leaves out. One more, or another one, is worse
    def add(code, sev, where, text, members=None):
        f = dict(code=code, severity=sev, where=where, text=re.sub(r"\(unnamed (\w+ )?at [^)]*\)", "(unnamed)", text)); out.append(f)
        if members is not None: f["members"] = [re.sub(r"\(unnamed (\w+ )?at [^)]*\)", "(unnamed)", str(m)) for m in members]
    # types
    defs = collections.defaultdict(dict)
    for u in us:
        for n, w in u["records"]:
            if n in u["layouts"]: defs[n].setdefault(w, tuple(map(str, (u["layouts"][n][0], [(f[0], f[1], re.sub(r"\(unnamed.*?\)", "(unnamed)", f[2])) for f in u["layouts"][n][2]]))))
    for n, d in sorted(defs.items()):
        if len(d) > 1:
            v = collections.defaultdict(list); [v[k].append(w) for w, k in d.items()]
            if len(v) > 1: add("ODR", "P2", min(d), f"{n}: {len(v)} different definitions: " + "; ".join(f"{k[0]} bytes at {', '.join(sorted(w)[:4])}{'...' if len(w) > 4 else ''}" for k, w in v.items()), [k for k, w in v.items() for _ in w])
            else: add("MULTI", "P3", min(d), f"{n}: defined {len(d)} times: {', '.join(sorted(d)[:6])}", list(d.values()))
    # functions, by address
    fn = collections.defaultdict(list); gl = collections.defaultdict(list); names = collections.defaultdict(set)
    key = lambda name, mangled: C.lookup(addr, mangled.lstrip("_\x01")) or C.lookup(addr, name)
    for u in us:
        for n, q, st, body, w, m in u["functions"]:
            a = key(n, m)
            if a and a not in FOLDED and st != "method" and "(" in q: fn[a].append((n, signature(q, u["layouts"]), u["layouts"], body, w, u["typedefs"]))
    for a, v in sorted(fn.items()):
        seen = {}; 
        for n, (cv, r, args, var), lay, body, w, td in v:
            k = (cv, abi(r, lay, td), None if args is None else tuple(abi(x, lay, td) for x in args), var); seen.setdefault(k, []).append((n, r, args, body, w))
        full = {k: x for k, x in seen.items() if k[2] is not None}
        show = lambda k, x: f"{k[1]} {k[0]}({', '.join(k[2]) if k[2] is not None else '?'}) at {x[0][4]} (x{len(x)}{', definition' if any(y[3] for y in x) else ''})"
        if len({(k[0], k[2], k[3]) for k in full}) > 1 or len({k[1] for k in full}) > 1 and {"float", "double"} & {k[1] for k in full}: add("SIG", "P1" if any(y[3] for x in full.values() for y in x) else "P2", v[0][4], f"{a:#x} {v[0][0]}: " + " | ".join(show(k, x) for k, x in full.items()), list(full))
        elif len({k[1] for k in full}) > 1: add("SIGTYPE" if {k[1] for k in full} == {"void", "word"} else "SIGRET", "P3" if {k[1] for k in full} == {"void", "word"} else "P2", v[0][4], f"{a:#x} {v[0][0]}: return type differs: " + " | ".join(show(k, x) for k, x in full.items()), list(full))
        # sign and width, which decide how a value is extended and compared; void and pointers say nothing here
        sr, sa = collections.defaultdict(list), collections.defaultdict(lambda: collections.defaultdict(list))
        for n, (cv, r, args, var), lay, body, w, td in v:
            g = grain(r, lay, td)
            if g: sr[g].append(w)
            for i, x in enumerate(args or []):
                g = grain(x, lay, td)
                if g and g not in ("s32", "u32"): sa[i][g].append(w)
                elif g: sa[i]["32"].append(w)
        if len(sr) > 1: add("SIGSIGN", "P2", v[0][4], f"{a:#x} {v[0][0]}: result is " + " | ".join(f"{g} at {w[0]} (x{len(w)})" for g, w in sorted(sr.items())), sorted(sr))
        for i, d in sorted(sa.items()):
            if len(d) > 1: add("SIGSIGN", "P2", v[0][4], f"{a:#x} {v[0][0]}: argument {i + 1} is " + " | ".join(f"{g} at {w[0]} (x{len(w)})" for g, w in sorted(d.items())), (i, sorted(d)))
    # globals, by address
    for u in us:
        for n, q, st, init, w, m in u["variables"]:
            a = key(n, m)
            if a: s, k = shape(q, u["layouts"]); gl[a].append((n, q, s, k, w, st, u["typedefs"])); names[n].add(a)
    span = {}
    for a, v in gl.items():
        kinds = {(x[2], x[3].replace("[]", "")) for x in v if not (x[3].endswith("[]") and x[2] is None)}; ns = {x[0] for x in v}; sizes = {x[2] for x in v if x[2]}
        given = {x for x in ns if not C.AUTO.match(x)}
        if len(ns) > 1: add("GNAME", "P2" if len(given) > 1 else "P3", v[0][4], f"{a:#x} is called " + ", ".join(sorted(ns)), sorted(ns))
        if len({k for _, k in kinds}) > 1 or len(sizes) > 1:
            t = collections.Counter(x[1] for x in v); add("GTYPE", "P2", v[0][4], f"{a:#x} {v[0][0]}: " + ", ".join(f"{q} (x{c})" for q, c in t.most_common(8)), sorted({(x[1], x[2] or 0) for x in v}))
        else:
            g = collections.defaultdict(list); [g[q].append(w) for q, w in ((grain(re.sub(r"(\s*\[\d*\])+$", "", x[1]), {}, x[6]), x[4]) for x in v) if q]
            if len(g) > 1: add("GSIGN", "P2", v[0][4], f"{a:#x} {v[0][0]}: " + " | ".join(f"{q} at {w[0]} (x{len(w)})" for q, w in sorted(g.items())), sorted(g))
        if sizes: span[a] = (max(sizes), v[0][0], v[0][4], next(x[1] for x in v if x[2] == max(sizes)))
    for n, a in names.items():
        if len(a) > 1: add("GADDR", "P1", "", f"{n} names several addresses: {', '.join(map(hex, a))}", sorted(a))
    order = sorted(gl); 
    for i, a in enumerate(order):
        if a not in span: continue
        s, n, w, q = span[a]; inside = [b for b in order[i + 1:i + 400] if b < a + s]
        if inside: add("OVERLAP", "P2", w, f"{a:#x} {n} ({q}, {s} bytes) contains " + ", ".join(f"{gl[b][0][0]} (+{b - a:#x})" for b in inside[:8]) + (f" and {len(inside) - 8} more" if len(inside) > 8 else ""), [s] + [b - a for b in inside])
    # per unit
    for u in us:
        for code, w, text in u["findings"]: add(code, {"PTRDIFF": "P3", "IMPLICIT": "P2", "ARGS": "P2"}.get(code, "P1"), w, text)
        for e in u["errors"]: add("INCOMPLETE", "P1", u["file"], e)
        for f, args, t, size, w in u.get("allocs", []):
            i = ALLOCATORS.get(C.lookup(addr, f) or 0)
            if i is not None and i < len(args) and args[i] and size and int(args[i]) % size and not (int(args[i]) % 16 == 0 and size > 16 and int(args[i]) % size < 16): add("ALLOC", "P2", w, f"{f} of {args[i]} bytes stored as {t} ({size} bytes)")
    uniq = {(f["code"], f["where"], f["text"]): f for f in out}
    return sorted(uniq.values(), key=lambda f: (f["severity"], f["code"], f["where"])), dict(functions=fn, globals=gl)

def complete(us):
    """everything the analyzer has to say about these files: what the ledger, the report and verify.py all use"""
    found, x = tree_checks(us, C.load_syms())
    try: import callconv; found += callconv.findings(x["functions"])
    except (ImportError, OSError, SystemExit) as e: found.append(dict(code="INCOMPLETE", severity="P1", where="tools/callconv.py", text=f"declarations could not be compared with the original's code: {type(e).__name__} {e}"))
    return found + abi_check(us)

def abi_check(us):
    """The original compiler's sizeof / offsetof against clang's, for every named type of every file."""
    xdk, env = C.toolchain(); out = []; os.makedirs(j("build", "abi"), exist_ok=True); os.makedirs(os.path.join(C.CACHE, "abi"), exist_ok=True)
    stamp = hashlib.sha256(open(os.path.abspath(__file__), "rb").read()).hexdigest()
    def one(u):                                                                  # cached like the objects; only complete answers are kept
        src = j(*u["file"].split("/"))
        if not os.path.exists(src): return check_one(u)
        c = os.path.join(C.CACHE, "abi", hashlib.sha256((stamp + C.stamp_of(src) + json.dumps([u["file"], u["records"], u["layouts"], u.get("tags")], sort_keys=True)).encode()).hexdigest()[:32] + ".json")
        if os.path.exists(c): return json.load(open(c))
        r = check_one(u)
        if not any(f["code"] == "INCOMPLETE" for f in r): t = f"{c}.{os.getpid()}"; json.dump(r, open(t, "w")); C.put(t, c)
        return r
    def check_one(u):
        src = j(*u["file"].split("/")); body = "\n"; n = 0; missing = []
        lost = lambda t: dict(code="INCOMPLETE", severity="P1", where=u["file"], text=f"layout could not be checked with the original compiler: {t}")
        if not os.path.exists(src): return [lost("the file is missing")]
        for name, w in u["records"]:
            l = u["layouts"].get(name)
            if not l: missing.append(name); continue
            t = name if src.endswith(".cpp") else f"T_{n}"
            body += f"typedef char abi_{n}[sizeof({name}) == {l[0]} ? 1 : -1]; /* {name} */\n"; n += 1
            for off, bit, f in l[2]:
                m = re.search(r" (\w+)$", f)
                if m and bit < 0 and "(anonymous" not in f and "vtable" not in f and "base)" not in f and not src.endswith(".cpp"): body += f"typedef char abi_{n}[(int)&(({name} *)0)->{m.group(1)} == {off} ? 1 : -1]; /* {name}.{m.group(1)} */\n"; n += 1
        if not n: return [lost(f"{x}: clang gave no layout") for x in missing]
        # each type under the one spelling that names it (X, struct X or union X): a wrong spelling makes the test meaningless
        res = []; kw = lambda name: "" if src.endswith(".cpp") else u.get("tags", {}).get(name, "")
        for _ in (0,):
            text = f'#include "{src}"\n' + re.sub(r"sizeof\((\w+)\)", lambda m: f"sizeof({kw(m.group(1))}{m.group(1)})", re.sub(r"\(\((\w+) \*\)0\)", lambda m: f"(({kw(m.group(1))}{m.group(1)} *)0)", body))
            tmp = j("build", "abi", hashlib.md5(u["file"].encode()).hexdigest() + os.path.splitext(src)[1]); open(tmp, "w").write(text)
            r = subprocess.run([os.path.join(xdk, "bin", "vc71", "CL.Exe"), "/nologo", "/Zs", "/W0", *C.extra_flags(src), "/ML", "/D_XBOX", "/I" + j("include"), tmp], env=env, capture_output=True, text=True); lines = text.splitlines(); bad = []; other = []
            stop = re.search(r"fatal error (C\d+: .*)", r.stdout)
            if stop or r.returncode and not re.search(r"\(\d+\) : error C", r.stdout): return [lost(stop.group(1) if stop else f"the compiler ended with code {r.returncode}")]
            for m in re.finditer(r"\((\d+)\) : error (C\d+): (.*)", r.stdout):
                l = lines[int(m.group(1)) - 1] if int(m.group(1)) <= len(lines) and os.path.basename(tmp).lower() in r.stdout[r.stdout.rfind("\n", 0, m.start()) + 1:m.start()].lower() else ""; (bad if m.group(2) == "C2118" else other).append((re.search(r"/\* (.*?) \*/", l) or [None, m.group(3)])[1])
            here = [dict(code="ABI", severity="P1", where=u["file"], text=f"{b}: the original compiler lays this out differently") for b in bad if b not in other]   # with a wrong spelling (X for struct X) the sizeof means nothing
            res += [x for x in here if x not in res]
        return res + [lost(o) for o in sorted(set(other))] + [lost(f"{x}: clang gave no layout") for x in missing]
    with ThreadPoolExecutor(4) as pool:
        for r in pool.map(one, us): out += r
    return out

def main():
    a = sys.argv[1:]; out = only = None; full = "--all" in a; a = [x for x in a if x != "--all"]
    if "--json" in a: i = a.index("--json"); out = a[i + 1]; del a[i:i + 2]
    if "--only" in a: i = a.index("--only"); only = a[i + 1].split(","); del a[i:i + 2]
    us = units([os.path.abspath(x) for x in a] or C.sources()); found = complete(us)
    if only: found = [f for f in found if f["code"] in only]
    if out: json.dump(found, open(out, "w"), indent=1)
    n = collections.Counter((f["severity"], f["code"]) for f in found); undone = sum(f["code"] == "INCOMPLETE" for f in found)
    for f in found:
        if full or f["severity"] in ("P0", "P1"): print(f"{f['severity']} {f['code']:8} {f['where']}  {f['text'][:300]}")
    print("; ".join(f"{s} {c} {k}" for (s, c), k in sorted(n.items())) or "nothing found"); undone and print(f"INCOMPLETE: {undone} checks could not be made"); return 2 if undone else 1 if any(s in ("P0", "P1") for s, _ in n) else 0
if __name__ == "__main__": C.slots.take("check" if any(a.endswith((".c", ".cpp")) for a in sys.argv) else "verify"); sys.exit(main())
