"""The check to run before a pull request: nothing that matched before may be lost.

usage: python tools/verify.py            compile everything and compare it with the accepted lists
       python tools/verify.py --quick    only what needs neither the game nor the compiler: progress figures, lists, links in the documents

Exit codes: 0 passed, 1 a problem, 2 INCOMPLETE. Incomplete means that something could not be checked. It is never a pass.
"""
import csv, hashlib, json, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress
j = progress.j

def rows(name):
    with open(j("config", name), encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))

def sections():
    """one hash over name, address and contents of every section of orig/default.xbe"""
    d = open(j("orig", "default.xbe"), "rb").read(); u = lambda o: struct.unpack_from("<I", d, o)[0]; base = u(0x104); h = hashlib.sha256()
    for i in range(u(0x11C)):
        _, va, _, raw, size, name = struct.unpack_from("<6I", d, u(0x120) - base + i * 56)
        h.update(d[name - base:d.index(b"\0", name - base)] + b"\0" + struct.pack("<II", va, size) + d[raw:raw + size])
    return h.hexdigest()

def links():
    """links between the documents that lead nowhere, and how many were looked at"""
    out, n = [], 0
    for top, ds, fs in os.walk(j()):
        ds[:] = [d for d in ds if d not in ("build", "orig") and (d == ".github" or not d.startswith("."))]
        for f in fs:
            if f.endswith(".md"):
                p = os.path.join(top, f)
                for m in re.finditer(r"\]\((?!https?:|mailto:|#)([^)#\s]+)", open(p, encoding="utf-8").read()):
                    n += 1
                    if not os.path.exists(os.path.normpath(os.path.join(top, m[1]))):
                        out.append(f"{os.path.relpath(p, j())}: the link to {m[1]} leads nowhere")
    return out, n

def quick():
    bad, n = links(); known = {r["address"].lower(): r for r in rows("functions.csv")}; matched = rows("matched.csv") + rows("matched_fesl.csv")
    listed = {a for a, r in known.items() if r["state"] == "matching"}
    if listed != {f"0x{int(r['address'], 16):06x}" for r in matched}:
        bad.append("config/functions.csv and config/matched.csv with config/matched_fesl.csv do not list the same matches")
    for r in known.values():
        if r["file"] and not os.path.exists(j(*r["file"].split("/"))):
            bad.append(f"config/functions.csv: {r['file']} does not exist")
    sys.argv = [sys.argv[0], "--check"]
    if progress.main():
        bad.append("the progress figures do not agree")
    print(f"{n} links, {len(known):,} listed functions and {len(matched):,} listed matches looked at")
    return bad

def full():
    if not os.path.exists(j("orig", "default.xbe")) or not os.path.exists(j("config", "local.json")):
        print("INCOMPLETE: orig/default.xbe or config/local.json is missing (docs/SETUP.md). Nothing was compiled."); return None
    want = json.load(open(j("config", "target.json"), encoding="utf-8"))["sections"]
    if not want:
        print("INCOMPLETE: config/target.json does not say yet which executable is the target. Nothing was compiled."); return None
    if sections() != want:
        print("INCOMPLETE: orig/default.xbe is not the untouched retail executable this project targets (docs/SETUP.md). Nothing was compiled."); return None
    import check as C
    paths = C.sources(); found, problems = C.check_all(paths); bad = [f"{k} {f}: {t.strip()[:200]}" for k, f, t in problems if k != "WARNING"]
    match = {r["address"]: r for r in found if r["status"] == "MATCH"}; game, fesl = ({int(r["address"], 16): r for r in rows(n)} for n in ("matched.csv", "matched_fesl.csv")); want = {**game, **fesl}; apart = set(C.not_counted()); made = {r["address"]: r for r in found if r["address"]}
    for a, r in sorted(want.items()):
        if a not in match:
            bad.append(f"LOST {a:#x} {r['name']} ({r['file']}) no longer matches")
    for a in sorted(set(match) - set(want) - apart):
        print(f"NEW   {a:#x} {match[a]['name']} ({match[a]['file']}) matches")
    for r in rows("equivalent.csv"):
        a = int(r["address"], 16)
        if a not in match and (a not in made or made[a]["sha"] != r["sha"]):
            bad.append(f"RETEST {a:#x} {r['name']} ({r['file']}): its code changed since the differential tests were recorded")
    for r in found:
        if r["status"] in ("DUPLICATE", "PADDING", "SHORT"):
            bad.append(f"{r['status']} {r['address']:#x} {r['name']} ({r['file']})")
    print(f"{len(paths)} files and {len(found):,} functions compiled; {len(set(match) - apart):,} match, {len(want):,} are on the accepted list")
    print(f"game: {len(game):,} matches on the list; FESL, counted separately: {len(fesl):,}; identical but not counted: {len(apart & set(match))}")
    if not paths or not found or not want:
        print("INCOMPLETE: nothing to compare"); return None
    return bad

if __name__ == "__main__":
    only = "--quick" in sys.argv; bad = quick(); more = [] if only else full()
    for b in bad + (more or []):
        print("PROBLEM", b)
    if more is None:
        sys.exit(2)
    print("FAILED" if bad + more else "passed" + (" (quick check only: no code was compared)" if only else ""))
    sys.exit(1 if bad + more else 0)
