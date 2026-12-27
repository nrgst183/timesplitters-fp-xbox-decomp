"""True copies of one function of the original: which of them counts, and what is only a copy. Used by check.py after everything is compared.

SHARED     the same name in several files: a body that stands in a header, or what the compiler makes itself. config/shared.csv, one row for each name
ALIAS      other names at the same address: the linker of the original folded equal functions. config/aliases.csv, one row for each name; a name that a baseline has needs none and keeps the MATCH
DISCARDED  a copy of a deleting destructor that differs from the kept one in the one call of the class's own destructor, compared by bytes; or the compiler's own loop ??_I, which nothing of ours refers to

A row counts only when its column `by` says "reviewed": whoever reviews the match enters it. What no rule takes stays DUPLICATE (or DIFF) and says why; none of the three is in any count, in the coverage or in the ownership.
`place` is where the original shows it: call:ADDRESS (of the call instruction), jump:ADDRESS (of a jump that is the last instruction of a function) or table:ADDRESS (of the entry). Both sides are read there: the original leads to the address, and our MATCHING code, or our table whose own address stands in
matching code and whose entries all compare, has this name there. A place that this run did not compile settles nothing."""
import csv, hashlib, os, re, struct
import check as C
SHARED = ["address", "name", "owner", "header", "line", "place", "reason", "by"]; ALIAS = ["address", "first", "second", "place", "function", "cleanup", "construct", "destroy", "reason", "by"]
UNSHOWN = {(0x3AA1D0, "??0FeslPacket@@QAE@XZ")}      # the only function whose place our code does not show: both callers do not match yet; read by name
def rows_of(name, columns):
    p = C.j("config", name)
    if not os.path.exists(p): return []
    with open(p, encoding="utf-8", newline="") as f: rs = list(csv.DictReader(f))
    return [{k: (r.get(k) or "").strip() for k in columns} for r in rs]
def signed(e): return [] if re.fullmatch("reviewed", e["by"]) else ["the row does not say that it was reviewed (column by)"]
def spaces(t): return re.sub(r"\s+", " ", t)

# ---- the place in the original, and in ours
class Evidence:
    """what the matching code and the tables of this run show"""
    def __init__(self, rows, objects, read, addr):
        self.rows, self.read, self.addr = rows, read, addr; self.objects = objects; self.seen = None
        self.code = [r for r in rows if r["address"] and r["size"]]
    def word(self, va):
        try: return struct.unpack("<I", self.read(va, 4))[0]
        except ValueError: return None
    def tables(self):
        """[(file, table, its address, [(names of the entry in our object, address it leads to)])] of every table whose address stands in matching code"""
        if self.seen is None:
            at = {}; self.seen = []
            for r in self.code:
                if r["status"] == "MATCH": [at.setdefault(s, set()).add(t) for _, kind, s, t, _, _ in r["refs"] if kind == "name" and s.startswith("??_7")]
            for n, t in self.by_start_value().items(): at.setdefault(n, {t})
            for rel, obj in self.objects: self.seen += [(rel, n, min(at[n]), e) for n, e in vtables(obj) if len(at.get(n, ())) == 1]
        return self.seen
    def by_start_value(self):
        """{table: its address}, where no code shows it: it stands in the start value of ONE named object, which compares whole and whose own address a matching function names. One step, no start value behind another"""
        named = {t for r in self.code if r["status"] == "MATCH" for _, kind, _, t, _, _ in r["refs"] if kind == "name"}; out = {}
        for rel, obj in self.objects:
            own = C.near(self.addr, rel); faults = None
            for thing, off, table in pointers(obj):
                va = C.lookup(own, thing); w = self.word(va + off) if va else None
                if va not in named or not w or C.lookup(own, table) != w: continue
                faults = [x.split(" ")[0] for _, x in C.data_check([(rel, obj)], self.addr, self.read)[0]] if faults is None else faults
                if f"{va:#x}" not in faults: out[table] = w
        return out
    def table(self, place, name, address):
        if self.word(place) != address: return [f"the original does not hold the address at {place:#x}"]
        here = [(rel, n, t, e) for rel, n, t, e in self.tables() if t <= place < t + 4 * len(e)]
        if not here: return [f"no table at {place:#x} whose address stands in matching code was compiled in this run"]
        why = f"our table has another name at {place:#x}"
        for rel, n, t, e in here:
            own = C.near(self.addr, rel)
            if (place - t) % 4 or name not in e[(place - t) // 4]: continue
            odd = [names[0] for k, names in enumerate(e) if not any(C.lookup(own, x) == self.word(t + 4 * k) for x in names)]
            if not odd: return []
            why = f"our table {n} does not compare in every entry: {odd[0]}"
        return [why]
    def call(self, place, name, address, jump=False):
        word = "jump" if jump else "call"
        try: q = self.read(place, 5); hit = q[0] == (0xE9 if jump else 0xE8) and (place + 5 + struct.unpack("<i", q[1:])[0]) & 0xFFFFFFFF == address
        except ValueError: hit = False
        if not hit: return [f"no {word} of the function at {place:#x}"]
        inside = [r for r in self.code if r["address"] <= place < r["address"] + r["size"]]
        if not inside: return [f"the function with the {word} at {place:#x} was not compiled in this run"]
        sure = [r for r in inside if r["status"] == "MATCH"]
        if not sure: return [f"the function with the {word} at {place:#x} does not match"]
        if jump and not any(r["address"] + r["size"] == place + 5 for r in sure): return [f"the jump at {place:#x} is not the last instruction of its function"]
        return [] if any(r["address"] + off == place + 1 and s == name and t == address and typ == 0x14 for r in sure for off, _, s, t, _, typ in r["refs"]) else [f"our {word} at {place:#x} names another function"]
    def jump(self, place, name, address): return self.call(place, name, address, True)
    def at(self, e, name, address):
        m = re.fullmatch(r"(call|jump|table):(0x[0-9a-fA-F]+)", e["place"])
        if not m: return ["place is call:ADDRESS, jump:ADDRESS or table:ADDRESS"]
        why = getattr(self, m[1])(int(m[2], 16), name, address)
        if why and (address, name) in UNSHOWN and m[1] == "call" and "does not match" in why[0]: return []
        return why
def pointers(obj):
    """[(object, offset, table)]: named data of an object file whose start value holds the address of a table"""
    d = open(obj, "rb").read(); _, ns, _, sp, nsym, opt, _ = struct.unpack_from("<HHIIIHH", d); strs = sp + nsym * 18; syms = {}; i = 0; out = []
    while i < nsym:
        n, v, sec, typ, cls, aux = struct.unpack_from("<8sIhHBB", d, sp + i * 18)
        if n[:4] == b"\0" * 4: o = strs + struct.unpack("<I", n[4:])[0]; n = d[o:d.index(b"\0", o)]
        syms[i] = n.rstrip(b"\0").decode("latin1"), v, sec, cls; i += 1 + aux
    things = [(re.sub(r"^\?(\w+)@@3.*", r"\1", n).lstrip("_"), v, sec) for n, v, sec, cls in syms.values() if sec > 0 and cls in (2, 3) and not n.startswith((".", "$", "??_"))]
    for k in range(1, ns + 1):
        h = struct.unpack_from("<8s6IHHI", d, 20 + opt + (k - 1) * 40)
        for r in range(h[7]) if not h[9] & 0x20 else ():
            a, si, t = struct.unpack_from("<IIH", d, h[5] + r * 10); mine = max((x for x in things if x[2] == k and x[1] <= a), key=lambda x: x[1], default=None)
            if mine and t == 6 and syms[si][0].startswith("??_7") and d[h[4] + a:h[4] + a + 4] == b"\0" * 4: out.append((mine[0], a - mine[1], syms[si][0]))
    return out
def vtables(obj):
    """[(name, [names of each entry])] of the tables of an object. An entry ??_E.. is also the name that this object itself gives it as the weak other name"""
    d = open(obj, "rb").read(); _, ns, _, sp, nsym, opt, _ = struct.unpack_from("<HHIIIHH", d); strs = sp + nsym * 18; syms = {}; i = 0; out = []
    while i < nsym:
        n, v, sec, typ, cls, aux = struct.unpack_from("<8sIhHBB", d, sp + i * 18)
        if n[:4] == b"\0" * 4: o = strs + struct.unpack("<I", n[4:])[0]; n = d[o:d.index(b"\0", o)]
        syms[i] = n.rstrip(b"\0").decode("latin1").lstrip("_"), v, sec, cls, struct.unpack_from("<I", d, sp + (i + 1) * 18)[0] if aux and cls == 105 else None; i += 1 + aux
    for name, v, sec, cls, _ in syms.values():
        if sec <= 0 or not name.startswith("??_7"): continue
        h = struct.unpack_from("<8s6IHHI", d, 20 + opt + (sec - 1) * 40); size = min([x[1] for x in syms.values() if x[2] == sec and x[1] > v] + [h[3]]) - v; e = {}
        for r in range(h[7]):
            a, si, _ = struct.unpack_from("<IIH", d, h[5] + r * 10)
            if v <= a < v + size: s = syms[si]; e[(a - v) // 4] = [s[0]] + ([syms[s[4]][0]] if s[4] in syms else [])
        if e and len(e) == max(e) + 1 == size // 4: out.append((name, [e[k] for k in range(len(e))]))
    return out

# ---- the text
def parts(name):
    """(what it is, name in the source, class) of a decorated name: "free", "member", or "made" for a deleting destructor"""
    m = re.match(r"\?\?(0|1|_G|_E)(?:\?\$(\w+)@|(\w+)@@)", name)
    if m: c = m[2] or m[3]; return ("made" if m[1][0] == "_" else "member"), {"0": c, "1": "~" + c}.get(m[1], ""), c
    m = re.match(r"\?(\w+)@(?:\?\$(\w+)@|(\w+)@@)", name)
    if m: return "member", m[1], m[2] or m[3]
    m = re.match(r"\?(\w+)@@", name); return "free", m[1] if m else name, ""
def header_faults(e, texts):
    """the definition stands once in the project, in the header the row names, and `line` is its head as it stands there"""
    kind, f, c = parts(e["name"]); bare = {k: spaces(C.bare_text(t)) for k, t in texts.items() if (c or f) in t}; out = []; line = spaces(e["line"]); n = {k: t.count(line) for k, t in bare.items() if line and line in t}
    if not line or sum(n.values()) != 1: out.append(f"the line stands {sum(n.values())} times in the project, not once")
    elif e["header"] not in n or not e["header"].endswith(".h"): out.append(f"the line stands in {next(iter(n))}, not in the header {e['header']}")
    if c:
        head = re.compile(rf"\b(?:class|struct)(?: __declspec\([^)]*\))? {c}\b(?: ?:[^;{{}}()]*)? ?\{{"); heads = [(k, m) for k, t in bare.items() for m in head.finditer(t)]
        if len(heads) != 1: out.append(f"{len(heads)} definitions of the class {c}")
        nobody = kind == "member" and f[0] == "~" and not any(re.search(rf"~ ?{c} ?\(", t) for t in bare.values())
        if kind == "made" or nobody:
            if heads and not out and not heads[0][1].group(0).startswith(line): out.append(f"the line is not the head of the class {c}")
            return out
        own = re.compile(rf"\b{c} ?(?:<[^<>;]*> ?)?:: ?{re.escape(f)} ?\((?:[^()]|\([^()]*\))*\)(?: const)?(?: ?:[^;{{}}]*)? ?\{{"); made = [k for k, t in bare.items() for _ in own.finditer(t)]
        if any(not k.endswith(".h") for k in made): out.append(f"{next(k for k in made if not k.endswith('.h'))} defines {c}::{f}")
        if len(made) > 1: out.append(f"{len(made)} definitions of {c}::{f} outside of the class")
        if not out:
            t = bare[e["header"]]; at = t.index(line)
            if not re.match(r" ?(?:const ?)?(?::[^;{}]*)?\{", t[at + len(line):]) or not re.search(rf"(?<![\w~]){re.escape(f)} ?\(", line): out.append("the line is not the head of the definition")
            elif not made and not in_class(t, heads[0], e["header"], at): out.append(f"the line does not stand in the class {c}")
        return out
    d = C.definitions(f, {k: t for k, t in texts.items() if f in t})
    if len(d) != 1: out.append(f"{len(d)} definitions: " + ", ".join(k for k, _ in d))
    elif d[0][0] != e["header"] or not e["header"].endswith(".h"): out.append(f"defined in {d[0][0]}, not in the header {e['header']}")
    elif not re.search(r"\b(?:__inline|inline|__forceinline)\b", d[0][1]) or re.search(r"\bstatic\b", d[0][1]): out.append("the definition is not __inline, or static")
    elif not out and not re.search(rf"\b{re.escape(f)} ?\(", line): out.append("the line is not the head of the definition")
    return out
def in_class(t, head, header, at):
    k, m = head; depth = 0
    if k != header or at < m.start(): return False
    for i in range(m.end() - 1, len(t)):
        depth += (t[i] == "{") - (t[i] == "}")
        if not depth: return at < i
    return False

# ---- one name in several files
COPY = re.compile(rb"\x56\x8B\xF1\xE8(....)\xF6\x44\x24\x08\x01\x74\x09\x56\xE8(....)\x83\xC4\x04\x8B\xC6\x5E\xC2\x04\x00", re.S); IN_LINE = re.compile(rb"\xF6\x44\x24\x04\x01\x56\x8B\xF1\xC7\x06(....)\x74\x09\x56\xE8(....)\x83\xC4\x04\x8B\xC6\x5E\xC2\x04\x00", re.S)
def discarded(r, kept, read, addr):
    """[] when this copy of a deleting destructor is the kept one but for the class's destructor D: D is one jump and this copy calls where it leads, everything else equal; or D is the 7 bytes `mov [ecx], T; ret` and this copy has it
    in line, in exactly the bytes above and no others, with T the address of the table ??_7 of the same class and the same function for `delete`"""
    c = parts(r["name"])[2]; o, u = bytes(kept["code"]), bytes(r["code"])
    if parts(r["name"])[0] != "made" or r.get("selection") != 2 or r["missing"]: return ["it is no copy of a deleting destructor with COMDAT selection 2"]
    calls = [(off, t) for off, _, s, t, _, typ in kept["refs"] if typ == 0x14 and s.startswith(f"??1{c}@@")]; to = lambda x, at: next((t for a, _, _, t, _, typ in x["refs"] if a == at and typ == 0x14), None)
    if len(calls) != 1: return ["the kept copy does not call the destructor of the class once"]
    off, d = calls[0]; refs = lambda x: [(a, t, typ) for a, _, _, t, _, typ in x["refs"] if a != off]; hide = lambda b: b[:off] + b[off + 4:]
    try: q = read(d, 7)
    except ValueError: return ["the destructor cannot be read"]
    if q[0] == 0xE9: return [] if to(r, off) == d + 5 + struct.unpack("<i", q[1:5])[0] and len(o) == len(u) and hide(o) == hide(u) and refs(kept) == refs(r) else ["more differs than the one call"]
    m, n = COPY.fullmatch(o), IN_LINE.fullmatch(u); t = struct.unpack("<I", q[2:6])[0]
    if q[:2] != b"\xC7\x01" or q[6] != 0xC3: return ["the destructor is neither one store of a table and a return, nor one jump"]
    if not m or not n or off != 4: return ["the bytes are not those of the destructor called and in line"]
    if struct.unpack("<I", n[1])[0] != t or C.lookup(addr, f"??_7{c}@@6B@") != t: return ["another table is stored"]
    return [] if to(r, 18) and to(r, 18) == to(kept, 17) else ["another function deletes the memory"]
def one_name(name, a, copies, rows, entries, texts, ev, read, addr):
    """(the copy that counts, [copies that are DISCARDED], what forbids it) for a name that several files send out"""
    mine = [e for e in entries if e["name"] == name or int(e["address"], 16) == a and e["name"] == name]; good = [r for r in copies if r["status"] in ("MATCH", "DUPLICATE")]; bad = []; out = []
    if len(mine) != 1: return None, [], ["no row in config/shared.csv" if not mine else "more than one row for the name"]
    e = mine[0]; owner = [r for r in copies if r["file"] == e["owner"]]; kept = next((r for r in owner if r in good), None)
    if int(e["address"], 16) != a: out.append(f"the row is for {e['address']}")
    if any(r["name"] == name and r["address"] != a for r in rows): out.append("the name also stands at another address")
    if len(owner) != 1 or not kept: out.append(f"not one matching copy in the owner {e['owner']}")
    for r in copies:
        if r in good:
            if r.get("selection") != 2: out.append(f"the copy in {r['file']} has COMDAT selection {r.get('selection')}, not 2")
            if kept and [x[:1] + x[3:4] for x in r["refs"]] != [x[:1] + x[3:4] for x in kept["refs"]]: out.append(f"the copy in {r['file']} refers to something else")
        elif not kept or discarded(r, kept, read, addr): out.append(f"the copy in {r['file']} is {r['status']}" + (f": {discarded(r, kept, read, addr)[0]}" if kept and parts(name)[0] == "made" else ""))
        else: bad.append(r)
    out += header_faults(e, texts()) + ev.at(e, name, a) + ([] if e["reason"] else ["no reason"]) + signed(e)
    return kept, bad if not out else [], out

LOOPS = {"??_I@YGXPAXIHP6EX0@Z@Z": "da94c4fd0399500b88cc8327302fa2b19ef9675a352277ebcf900edc58fc5ff8"}      # the loop over an array for destructors, as our compiler writes it: 49 bytes, no reference. The original kept the one of a library
def library(a):
    with open(C.j("config", "functions.csv"), encoding="utf-8", newline="") as f: return any(int(r["address"], 16) == a and r["kind"] == "library" for r in csv.DictReader(f))
def referred(obj, name):
    """does code or data of this object refer to the function? The debug section .debug$F alone does not count"""
    d = open(obj, "rb").read(); _, ns, _, sp, nsym, opt, _ = struct.unpack_from("<HHIIIHH", d); strs = sp + nsym * 18; syms = {}; i = 0
    while i < nsym:
        n, v, sec, typ, cls, aux = struct.unpack_from("<8sIhHBB", d, sp + i * 18)
        if n[:4] == b"\0" * 4: o = strs + struct.unpack("<I", n[4:])[0]; n = d[o:d.index(b"\0", o)]
        syms[i] = n.rstrip(b"\0").decode("latin1").lstrip("_"), sec; i += 1 + aux
    home = {sec for n, sec in syms.values() if n == name and sec > 0}; mine = {k for k, (n, sec) in syms.items() if n == name or sec in home}
    for k in range(1, ns + 1):
        h = struct.unpack_from("<8s6IHHI", d, 20 + opt + (k - 1) * 40)
        if h[0] != b".debug$F" and k not in home and any(struct.unpack_from("<I", d, h[5] + r * 10 + 4)[0] in mine for r in range(h[7])): return True
    return False
def unused(r, obj):
    """is this the compiler's own loop, exactly its bytes, at an address of a library, and does nothing in its object refer to it? Then the linker leaves it out"""
    return r["name"] in LOOPS and r["status"] == "DIFF" and r.get("selection") == 2 and not r["refs"] and not r["missing"] and hashlib.sha256(bytes(r["code"])).hexdigest() == LOOPS[r["name"]] and library(r["address"]) and bool(obj) and not referred(obj, r["name"])

def unequal(rows, aliases):
    """a name of config/aliases.csv that is compiled has to come out as ALIAS or MATCH (its further copies as SHARED or DISCARDED). Without this nobody told when a folded function no longer equalled the original: its address keeps its match by the
    first name, and the baseline knows that one alone. A name that is compiled nowhere is told by verify.py, which sees the whole tree"""
    by = {}; [by.setdefault(r["name"], []).append(r) for r in rows]; out = []
    for e in aliases:
        for r in by.get(e["second"], ()):
            if r["status"] not in ("ALIAS", "MATCH", "SHARED", "DISCARDED"): out.append(("COPIES", r["file"], f"{e['address']} {e['second']}: folded in the original (config/aliases.csv), but ours is {r['status']}" + (f" there, {r['same']} of {r['size']} bytes the same" if r["address"] and r["size"] else ": the name has no address")))
    return out
def settle(rows, objects, read, addr, texts=None, base=None, shared=None, aliases=None):
    """what the module says above, on the rows of one check; returns the problems beside them"""
    by = {}; [by.setdefault(r["address"], []).append(r) for r in rows if r["address"] and r["size"]]; many = {a: l for a, l in by.items() if len(l) > 1 and any(r["status"] in ("MATCH", "DUPLICATE") for r in l) and {r["name"] for r in l} - {"$E" + str(k) for k in range(999)}}
    shared, aliases = C.shared() if shared is None else shared, C.aliases() if aliases is None else aliases; problems = []; kept_ = []; texts_ = lambda: kept_[0] if kept_ else kept_.append(C.project_texts() if texts is None else texts) or kept_[0]
    for r in rows:
        if r["name"] in LOOPS and r["address"] and unused(r, dict(objects).get(r["file"])): r["status"] = "DISCARDED"
    if not many: return problems + unequal(rows, aliases)
    ev = Evidence([dict(r) for r in rows], objects, read, addr); base = baseline() if base is None else base; new = []
    for a, l in sorted(many.items()):
        had = sum(r["status"] == "MATCH" for r in l); names = {}; [names.setdefault(r["name"], []).append(r) for r in l]; stands = {}; why = {}
        for n, copies in names.items():
            if n in C.MADE: copies = [r for r in copies if r["status"] in ("MATCH", "DUPLICATE", "SHARED")]
            sound = [r for r in copies if r["status"] in ("MATCH", "DUPLICATE")]
            if n in C.MADE: stands[n] = sound[:1]; continue                      # settle_made, by name
            if len(copies) == 1: stands[n] = sound; continue
            r, away, faults = one_name(n, a, copies, rows, shared, texts_, ev, read, addr)
            if faults: why[n] = faults; stands[n] = sound[:1]; continue
            stands[n] = [r]; new += [(x, "DISCARDED") for x in away] + [(x, "SHARED") for x in copies if x is not r and x not in away]
        there = [n for n in names if stands[n]]; keep = None
        if len(there) > 1:
            mine = {n: [e for e in aliases if e["second"] == n and int(e["address"], 16) == a] for n in there}; first = {e["first"] for es in mine.values() for e in es}; keep = base.get(a) if base.get(a) in there else next(iter(first)) if len(first) == 1 and next(iter(first)) in there else None
            if keep is None: [why.setdefault(n, []).append("the rows of config/aliases.csv do not agree which name keeps the match") for n in there]
            for n in there:
                if n == base.get(a): continue
                es = mine[n]; bad = ["no row in config/aliases.csv"] if not es else ["more than one row for the name and address"] if len(es) > 1 else []
                if not bad:
                    e = es[0]; bad = ev.at(e, n, a) + ([] if e["reason"] else ["no reason"]) + signed(e)
                    if e["function"]: bad += C.alias_faults(dict(e, first=e["first"]), stands[n][0]["code"], stands[n][0]["refs"], read, addr)
                if bad: why.setdefault(n, []).extend(bad)
            if keep: new += [(stands[n][0], "MATCH" if n == keep else "ALIAS" if n not in why and keep not in why else "DUPLICATE") for n in there]
        elif there and there[0] not in why: new.append((stands[there[0]][0], "MATCH"))
        for n, w in why.items():
            for r in names[n]:
                if r["status"] in ("MATCH", "DUPLICATE") or n in why and len(names[n]) > 1: r["why"] = list(dict.fromkeys(w))
        for r, st in new: r["status"] = st
        new = []
        if keep and keep in why:                                                       # no row takes the others either
            for n in there: n in why or [r.__setitem__("why", [f"{keep}, which would keep the match, is not settled"]) for r in stands[n]]
        now = sum(r["status"] == "MATCH" for r in l)
        for r in l:
            if r["status"] == "MATCH" and len(l) > 1 and not why: r.pop("why", None)
        if had and now != 1: problems.append(("COPIES", l[0]["file"], f"{a:#x}: {now} copies count as the match, not one"))
    return problems + unequal(rows, aliases)
def baseline():
    out = {}
    for f in ("matched.csv", "matched_fesl.csv"):
        if os.path.exists(C.j("config", f)): out.update({int(r["address"], 16): r["name"] for r in csv.DictReader(open(C.j("config", f), encoding="utf-8", newline=""))})
    return out
