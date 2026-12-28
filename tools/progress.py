"""Progress figures, counted from config/functions.csv.

usage: python tools/progress.py            print the figures
       python tools/progress.py --write    also write them into README.md, between the progress markers
       python tools/progress.py --check    fail if README.md or config/progress.json says something else

Four states, always kept apart:
  matching   the compiled function is the original byte for byte, every call target and data address included
  tested     other bytes, but it passed the differential tests recorded in config/equivalent.csv
  written    source exists; its behaviour is not verified
  missing    no source yet
FESL has one more: uncounted, which matches in every byte and is left out of the count (config/not_counted.csv says why).
Bytes are those of the original's functions without the jump tables behind them, each byte once. A byte that two functions share counts for the lower state.
Functions whose end in the original is uncertain are counted, but their bytes are left out. XDK and C runtime code is never part of these figures. FESL, the network library, is counted by itself.
"""
import collections, csv, json, os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
j = lambda *a: os.path.join(ROOT, *a)
STATES = ("matching", "tested", "written", "missing"); FESL_STATES = ("matching", "tested", "uncounted", "written", "missing")
START, END = "<!-- progress:start (written by tools/progress.py) -->", "<!-- progress:end -->"

def count(kind="game", states=STATES):
    functions, level, uncertain = collections.Counter(), {}, set()
    with open(j("config", "functions.csv"), encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f):
            if r["kind"] != kind:
                continue
            state = r["state"] or "missing"
            functions[state] += 1
            a = int(r["address"], 16)
            for x in range(a, a + int(r["size"] or 0)):
                if r["end"] == "uncertain":
                    uncertain.add(x)
                else:
                    level[x] = max(level.get(x, 0), states.index(state))
    n = collections.Counter(states[k] for x, k in level.items() if x not in uncertain)
    if set(functions) - set(states) or not functions:
        sys.exit("INCOMPLETE: config/functions.csv is empty or has an unknown state")
    out = {"functions": {s: functions[s] for s in states}, "bytes": {s: n[s] for s in states}}
    for v in out.values():
        v["total"] = sum(v.values())
    return out

def bar(share, width=30):
    full = int(share * width)
    return "█" * full + "░" * (width - full)

def percent(part, whole):
    """rounded to one decimal place, half up; a small rest never shows as nothing, and an unfinished whole never as 100%"""
    if part in (0, whole):
        return "0%" if not part else "100%"
    tenth = (2000 * part + whole) // (2 * whole)
    return "<0.1%" if tenth == 0 else ">99.9%" if tenth == 1000 else f"{tenth / 10:.1f}%"

def block(c, l, accepted):
    f, b = c["functions"], c["bytes"]
    line = lambda name, k: f"| {name} | {f[k]:,} | {percent(f[k], f['total'])} | {b[k]:,} | {percent(b[k], b['total'])} |"
    row = lambda name, v: f"| {name} | `{bar(v['matching'] / v['total'])}` | {percent(v['matching'], v['total'])} | {v['matching']:,} of {v['total']:,} |"
    return "\n".join([
        START, f"Accepted state of {accepted}. Percentages are rounded to one decimal place.", "",
        "| Matching | Progress | Share | Count |", "|---|---|---:|---:|",
        row("Game functions", f), row("Game code bytes", b), "",
        "| State of the game's own code | Functions | Share | Code bytes | Share |", "|---|---:|---:|---:|---:|",
        line("**Matching**: identical bytes, every address verified", "matching"), line("**Tested, not matching**: passed the recorded differential tests", "tested"),
        line("**Written, not verified**: source exists, behaviour not established", "written"), line("**Not written**", "missing"),
        f"| Total | {f['total']:,} | 100% | {b['total']:,} | 100% |", "",
        "| FESL network library, counted separately | Progress | Share | Count |", "|---|---|---:|---:|",
        row("FESL functions", l["functions"]), row("FESL code bytes", l["bytes"]), "",
        "| State of the FESL network library | Functions | Share | Code bytes | Share |", "|---|---:|---:|---:|---:|",
        *(f"| {name} | {l['functions'][k]:,} | {percent(l['functions'][k], l['functions']['total'])} | {l['bytes'][k]:,} | {percent(l['bytes'][k], l['bytes']['total'])} |" for name, k in (("**Matching**", "matching"), ("**Tested, not matching**", "tested"),
          ("**Identical bytes, not counted**", "uncounted"), ("**Written, not matching**", "written"), ("**Not written**", "missing")) if l["functions"][k] or k == "matching"),
        f"| Total | {l['functions']['total']:,} | 100% | {l['bytes']['total']:,} | 100% |", END])

def main():
    c = count(); stored = json.load(open(j("config", "progress.json"), encoding="utf-8")); wrong = []
    fesl = count("fesl", FESL_STATES)
    if fesl != stored["fesl"]:
        wrong.append("config/progress.json does not agree with config/functions.csv (FESL)")
    for k in c:
        if c[k] != stored[k]:
            wrong.append(f"config/progress.json does not agree with config/functions.csv ({k})")
    text = open(j("README.md"), encoding="utf-8").read()
    if text.count(START) != 1 or text.count(END) != 1:
        sys.exit("INCOMPLETE: README.md does not have its progress markers")
    a, z = text.index(START), text.index(END) + len(END); new = block(c, fesl, stored["accepted"])
    if "--write" in sys.argv and not wrong:
        open(j("README.md"), "w", encoding="utf-8", newline="\n").write(text[:a] + new + text[z:])
    elif text[a:z] != new:
        wrong.append("the progress table in README.md is out of date: python tools/progress.py --write")
    for k, v in c.items():
        print(f"{k:9} " + ", ".join(f"{s} {v[s]:,} ({percent(v[s], v['total'])})" for s in STATES) + f", total {v['total']:,}")
    print("FESL      " + ", ".join(f"{s} {fesl['functions'][s]:,}" for s in FESL_STATES) + f", total {fesl['functions']['total']:,} functions; {fesl['bytes']['matching']:,} of {fesl['bytes']['total']:,} bytes match")
    if "--check" in sys.argv or "--write" in sys.argv:
        for w in wrong:
            print("WRONG", w)
        return 1 if wrong else 0
    return 0

if __name__ == "__main__":
    sys.exit(main())
