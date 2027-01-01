"""The only way a check is called passed (the exit code of a script round a check says nothing about the check).
PASS needs BOTH: the check's own exit code 0, and its own line "0 problems, 0 incomplete checks". One without the other, a missing line, two that contradict each other, or an exception is no pass.

usage: python tools/verdict.py [-o LOG] TOOL [ARGS..]      runs tools/TOOL.py and judges it. The last line is VERDICT: PASS, FAIL or INCOMPLETE; exit code 0 only for PASS, 1, 2
       python tools/verdict.py --check [--tool TOOL] [--commit COMMIT] LOG [LOG..]      0 only if every one of these logs was written by -o, for this tool and this commit, and ends with VERDICT: PASS
With -o the screen gets the VERDICT line, and the first reasons when it is no pass: never pipe this through tail or grep and never put a command behind it, the exit code of the script would be that of the last one.
Scripts start every verification through this and go on only with `&&` or `|| exit 1`; nothing is announced from anything but the VERDICT line."""
import os, re, subprocess, sys
LINE = re.compile(r"(\d+) problems, (\d+) incomplete checks"); STATUS = re.compile(r"(PASSED|FAILED|INCOMPLETE) \(exit code (\d+)\)"); HEAD = "VERDICT OF "; WORDS = re.compile(r"(?:INCOMPLETE|NO RESULT|NOT PROCESSED|FAILED|FAIL)\b")
CHECKS = ("verify", "rederive", "reconcile", "refs", "libcheck", "difftest", "linkaudit", "codemap", "old_texts", "exact_texts", "selftest", *sorted(f[:-3] for f in os.listdir(os.path.dirname(os.path.abspath(__file__))) if re.fullmatch(r"test_\w+\.py", f)))      # what ends with the line

def close(problems=0, incomplete=0):
    """how every check ends: its result line, and the exit code that belongs to it"""
    p, i = int(problems), int(incomplete); print(f"{p} problems, {i} incomplete checks", flush=True); return 1 if p else 2 if i else 0

def tests(tool): return tool == "selftest" or tool.startswith("test_")      # a test of a checker prints such words on purpose: its own line and code decide
def judge(code, text, words=True):
    """("PASS", "FAIL" or "INCOMPLETE", why) from the exit code of the check itself and everything it printed"""
    lines = [l.strip() for l in text.splitlines()]; found = [tuple(map(int, m.groups())) for m in map(LINE.fullmatch, lines) if m]; said = [m.groups() for m in map(STATUS.match, lines) if m]
    p, i = max((x[0] for x in found), default=0), max((x[1] for x in found), default=0); against = []
    if not found: against.append("no result line")
    if code != 0: against.append(f"exit code {code}")
    if p or i: against.append(f"{p} problems, {i} incomplete checks")
    if len(set(found)) > 1: against.append("contradictory result lines")
    if found and (code == 0) != (p == i == 0): against.append("CONTRADICTORY: the exit code and the result line do not agree")
    if any(s != ("PASSED", "0") for s in said): against.append(f"it says {' '.join(next(s for s in said if s != ('PASSED', '0')))}")
    if words and (odd := next((l for l in lines if WORDS.match(l)), "")): against.append(f"it says {odd[:80]}") if not any(s != ("PASSED", "0") for s in said) else None
    if "Traceback (most recent call last)" in text: against.append("an exception")
    if not against: return "PASS", "exit code 0, 0 problems, 0 incomplete checks"
    return "FAIL" if p or code == 1 or any(l.startswith("FAIL") for l in lines) else "INCOMPLETE", "; ".join(against)

def passed(path, tool=None, commit=None):
    """does this log hold a finished run that passed? It is judged anew from what stands in it, not only by its last line"""
    try: l = open(path, encoding="utf-8", errors="replace").read().splitlines()
    except OSError: return False
    m = re.fullmatch(r"VERDICT: PASS \(exit code 0, 0 problems, 0 incomplete checks\): .+", l[-1]) if l else None
    h = re.fullmatch(re.escape(HEAD) + r"(\S+)(.*?)(?: \[commit (\w+)\])?", l[0]) if l else None
    if not h or tool and h[1] != tool or commit and not (h[3] and (h[3].startswith(commit) or commit.startswith(h[3]))): return False      # a log proves only its own run
    return bool(m) and sum(x.startswith("VERDICT: ") for x in l) == 1 and judge(0, "\n".join(l[1:-1]), not tests(h[1]))[0] == "PASS"

def at():
    """the commit the folder stands on when the check begins"""
    try: r = subprocess.run(["git", "-C", os.path.dirname(os.path.abspath(__file__)), "rev-parse", "HEAD"], capture_output=True, text=True)
    except OSError: return ""
    return f" [commit {r.stdout.strip()}]" if r.returncode == 0 else ""

def main(a):
    if a[:1] == ["--check"] and len(a) > 1:
        a = a[1:]; of = {}
        while a and a[0] in ("--tool", "--commit") and len(a) > 1: of[a[0][2:]] = a[1]; a = a[2:]
        if not a or a[0].startswith("-"): print(__doc__); return 2
        ok = [(p, passed(p, **of)) for p in a]; [print("PASS" if x else "NO PASS", os.path.basename(p)) for p, x in ok]; return 0 if all(x for _, x in ok) else 2
    log = a[1] if a[:1] == ["-o"] and len(a) > 2 else None; a = a[2:] if log else a
    tool = os.path.join(os.path.dirname(os.path.abspath(__file__)), (a[0] if a else "") + ".py")
    if not a or a[0].startswith("-") or not os.path.isfile(tool): print(__doc__); return 2
    what = " ".join(a)
    if log: open(log, "w", encoding="utf-8").write(HEAD + what + at() + "\n")                    # an older log is gone from here on: it cannot pass for this run
    r = subprocess.run([sys.executable, "-I", tool, *a[1:]], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8", errors="replace"); state, why = judge(r.returncode, r.stdout, not tests(a[0])); end = f"VERDICT: {state} ({why}): {what}"
    if log:
        with open(log, "a", encoding="utf-8") as f: f.write(r.stdout.rstrip("\n") + "\n" + end + "\n")
    else: print(r.stdout.rstrip("\n"))
    if log and state != "PASS": [print(l[:300]) for l in [l for l in r.stdout.splitlines() if re.match(r"(?!PASSED)[A-Z]{4,}\b", l)][:12]]      # the reasons, so that nobody pipes this through tail or grep and loses the exit code
    print(end); return {"PASS": 0, "FAIL": 1}.get(state, 2)
if __name__ == "__main__": sys.exit(main(sys.argv[1:]))
