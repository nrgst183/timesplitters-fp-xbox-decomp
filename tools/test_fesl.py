"""Tests of tools/fesl.py and of the way tools/link.py mixes src/fesl with the stand-in: lists, borders, objects. Nothing is linked. usage: python tools/verdict.py test_fesl"""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check as C, coverage, fesl as F, link as L, verdict
bad = 0
def expect(what, got, want):
    global bad
    if got != want: bad += 1; print(f"FAIL {what}\n  got  {got!r}\n  want {want!r}")
    else: print("ok  ", what)

# the lists
t, b = F.table(), F.borders(); u = {a: s for a, (s, k) in coverage.universe().items() if k == "third"}
expect("every function of FESL stands in config/fesl.csv, with the size that is counted", {a: r["size"] for a, r in t.items()}, u)
expect("what a function needs is a function of FESL", [hex(a) for a, r in t.items() if not r["needs"] <= set(t)], [])
held = [a for x in b.values() for a in x[0]]; expect("a function stands in one border, a border comes after borders that exist", (len(held) == len(set(held)), set(held) <= set(t), [k for k, x in b.items() if not set(x[1]) <= set(b)]), (True, True, []))
d_ = open(C.compile_all([F.STAND_IN])[0][3], "rb").read(); addr = C.load_syms(); names = F.defined(d_); inside = lambda a: a is not None and 0x3A9CB0 <= a < 0x3C837C
expect("the borders are exactly what the stand-in answers (deleting destructors apart, which the compiler makes)", sorted({hex(F.place(addr, n)) for n in names if inside(F.place(addr, n)) and not n.startswith(("??_G", "??_E"))}), sorted(map(hex, held)))
expect("each class of the stand-in belongs to a border", sorted(n for n in names if F.CLASS.match(n) and F.owner(n, addr, b) is None and n not in F.loose(d_)), [])

crt = [d_[20 + 40 * k:28 + 40 * k].rstrip(b"\0") for k in range(struct.unpack_from("<H", d_, 2)[0])]; expect("nothing of the stand-in runs before main: retail's list of start functions has nothing of it", [x for x in crt if x.startswith(b".CRT")], [])

# borders
T = {1: {"needs": {2, 5}}, 2: {"needs": {3}}, 3: {"needs": set()}, 5: {"needs": {6}}, 6: {"needs": set()}, 7: {"needs": set()}}; B = {"one": ({1}, ["two"], ["One"]), "two": ({5}, [], ["Two"]), "last": ({7}, ["one"], [])}
expect("a border needs all behind it up to the next one", [F.reach(k, T, B) for k in B], [{1, 2, 3}, {5, 6}, {7}])
expect("one function short: it stays with the stand-in", F.over({1, 2, 5, 6, 7}, T, B), ["two"])
expect("written, but what it comes after is not", F.over({1, 2, 3, 5, 7}, T, B), [])
expect("all written: one after the other", F.over({1, 2, 3, 5, 6, 7}, T, B), ["two", "one", "last"])
expect("by order, although functions are missing", F.over({1}, T, B, ["one"]), ["one"])

# objects: one function that calls a second one of the same object and a third outside
tmp = os.path.join(C.ROOT, "build", "test_fesl"); os.makedirs(tmp, exist_ok=True)
def made(name, functions, calls):
    """an object with functions of 16 bytes and calls [(from, to)]"""
    p = os.path.join(tmp, name); code = b"\xE8\0\0\0\0\xC3" + b"\xCC" * 10; ext = sorted({y for _, y in calls} - set(functions))
    L.obj(p, code * len(functions), [(n, 16 * i, 1, 2, None) for i, n in enumerate(functions)] + [(n, 0, 0, 2, None) for n in ext], [(16 * functions.index(x) + 1, y, 0x14) for x, y in calls]); return open(p, "rb").read()
def leads(d):
    """{function: name it calls} as the linker would see it"""
    s = {i: (n, v, sc) for i, n, v, sc, *_ in F.symbols(d)}; h = struct.unpack_from("<8s6IHHI", d, 20); at = {v: n for n, v, sc in s.values() if sc == 1}; r = [struct.unpack_from("<IIH", d, h[5] + 10 * k) for k in range(h[7])]
    return {at[o - 1]: s[i][0] for o, i, _ in r}
o = made("a.obj", ["_sub_300001", "_a_long_name_of_a_function"], [("_sub_300001", "_a_long_name_of_a_function"), ("_a_long_name_of_a_function", "_outside")])
g = F.give_up(o, {"_a_long_name_of_a_function"}, "stand_in_")
expect("a name given up: its body has another name, its users in the object ask outside", (F.defined(g), F.asked(g), leads(g)), ({"_sub_300001", "stand_in__a_long_name_of_a_function"}, {"_outside", "_a_long_name_of_a_function"}, {"_sub_300001": "_a_long_name_of_a_function", "stand_in__a_long_name_of_a_function": "_outside"}))
expect("a name shorter than eight letters, and nothing given up", (F.defined(F.give_up(made("b.obj", ["_f", "_g"], []), {"_f"}, "x_")), F.give_up(o, set(), "x_") == o), ({"x__f", "_g"}, True))
real = open(C.compile_all([C.j("src", "a", "netsocket.cpp")])[0][3], "rb").read(); one = next(n for n in sorted(F.defined(real)) if "sub_31560" in n or "sendTo@NetSocket" in n); h = F.give_up(real, {one}, "not_yet_")
p_ = os.path.join(tmp, "real.obj"); open(p_, "wb").write(h); q_ = os.path.join(tmp, "real0.obj"); open(q_, "wb").write(real)
body = lambda p: sorted((n.replace("not_yet_", "").lstrip("_"), bytes(c), [(o, x[0].replace("not_yet_", ""), y) for o, x, y in r]) for n, c, r, *_ in C.functions(p))
expect("an object of the compiler: every function keeps its bytes and references", (body(p_) == body(q_), len(F.defined(h)) == len(F.defined(real)), one in F.asked(h)), (True, True, True))

# check.py: names of one file, and what the compiler makes in every file
syms = {"$E1": 1, "a": 5, "src/fesl/x.cpp:$E1": 2}
expect("a name of one file goes first there and is unknown elsewhere", (C.near(syms, "src/fesl/x.cpp")["$E1"], C.near(syms, "src/n/globals.cpp")["$E1"], C.near({"src/fesl/x.cpp:$E3": 2}, "src/fesl/y.cpp").get("$E3")), (2, 1, None))
def twice(name, f="src/fesl/b.cpp", sel=2, st="DUPLICATE"): return [r["status"] for r in C.settle_made([dict(name=name, address=9, status="MATCH", selection=2, file="src/fesl/a.cpp"), dict(name=name, address=9, status=st, selection=sel, file=f)])]
expect("a deleting destructor in two files of src/fesl is no longer taken by its name alone: it needs its row (tools/copies.py)", (twice("??_GQueue@@UAEPAXI@Z"), twice("?pop@Queue@@QAEXXZ"), twice("??_GQueue@@UAEPAXI@Z", sel=1), twice("??_GQueue@@UAEPAXI@Z", f="src/a/b.cpp"), twice("??_GQueue@@UAEPAXI@Z", st="DIFF")),
       (["MATCH", "DUPLICATE"], ["MATCH", "DUPLICATE"], ["MATCH", "DUPLICATE"], ["MATCH", "DUPLICATE"], ["MATCH", "DIFF"]))

# names
Q = {"?v@Two@@UAEXXZ": 0x3A9DE0, "??_7Two@@6B@": 0x4B3170, "?w@Two@@UAEXXZ": 5}
expect("a name belongs to a border by address or class; a function of FESL outside of all borders to none, though its class has one", [F.owner(n, Q, B) for n in ("?v@Two@@UAEXXZ", "??_7Two@@6B@", "?w@Two@@UAEXXZ", "?x@Two@@UAEXXZ", "?x@Four@@UAEXXZ")], [None, "two", "two", "two", None])
L.obj(os.path.join(tmp, "c.obj"), b"", [("_common", 4, 0, 2, None), ("_wanted", 0, 0, 2, None)]); c_ = open(os.path.join(tmp, "c.obj"), "rb").read(); expect("a variable of C without a value is defined, not asked for", (F.defined(c_), F.asked(c_)), ({"_common"}, {"_wanted"}))

# the mixture
A = {"_f1": 1, "_f2": 2, "_f3": 3, "_f5": 5, "_f6": 6, "_f7": 7}; A = {k.lstrip("_"): v for k, v in A.items()}
st = made("st.obj", ["_f1", "_f5", "_f7", "?v@One@@UAEXXZ", "?v@Two@@UAEXXZ"], [("_f1", "_f5")]); s1 = made("s1.obj", ["_f1", "_f2", "_f5", "?v@One@@UAEXXZ", "?v@Two@@UAEXXZ"], [("_f1", "_f5")]); s2 = made("s2.obj", ["_f6"], []); both = {"s1": s1, "s2": s2}
gone, use, s, odd = F.mix(both, st, A, T, B, {1: "s1", 2: "s1", 5: "s1", 6: "s2"}, {1, 2, 5, 6})
expect("one border over: its names come from src/fesl, those of the others from the stand-in", (gone, sorted(use), F.defined(use["s1"]) & F.defined(s), "_f5" in F.defined(use["s1"]), "_f1" in F.defined(s), "?v@Two@@UAEXXZ" in F.defined(s), "?v@One@@UAEXXZ" in F.defined(s), leads(s)["_f1"], odd), (["two"], ["s1", "s2"], set(), True, True, False, True, "_f5", []))
expect("nothing over: nothing of src/fesl is linked and the stand-in is as it was", F.mix(both, st, A, T, B, {1: "s1"}, {1})[:3], ([], {}, st))
W_ = {1: "s1", 2: "s1", 5: "s1", 6: "s2"}; expect("written, but one of it does not match: not over by itself, over by order", [F.mix(both, st, A, T, B, W_, {1, 2, 5}, *x)[0] for x in ((), (["two"],))], [[], ["two"]])
expect("a name of both without a border is told", F.mix({"s": made("s.obj", ["_f5", "_f6", "_same"], [])}, made("t.obj", ["_f5", "_same"], []), A, T, B, {5: "s", 6: "s"}, {5, 6})[3], ["_same"])
expect("a stop tells its address and does not go on", F.stop(0x3B5670)[:8], bytes.fromhex("b870563b00cc") + b"\xEB\xFD")

# the order of the objects
expect("the files are linked in the order of the original's start functions, one without any behind", F.in_turn(["src/fesl/a.cpp", "src/fesl/b.cpp", "src/fesl/c.cpp", "src/fesl/d.cpp"], {"src/fesl/a.cpp:$E1": 9, "src/fesl/b.cpp:$E3": 4, "src/fesl/b.cpp:$E1": 8, "src/fesl/d.cpp:$E1": 6, "src/fesl/c.cpp:one": 1}), ["src/fesl/b.cpp", "src/fesl/d.cpp", "src/fesl/a.cpp", "src/fesl/c.cpp"])

# progress
R = {a: dict(size=10, needs=r["needs"], system_link="yes" if a < 4 else "no", file="x.cpp") for a, r in T.items()}; row = lambda a, s, f="src/fesl/x.cpp": dict(address=a, status=s, size=10, file=f)
s = F.states([row(1, "MATCH"), row(2, "DIFF"), row(3, "MATCH", "standins/fesl/fesl_offline.cpp"), row(6, "SHORT")], R, B)
w_ = F.by_word({1: "matching", 2: "written", 3: "matching", 5: "missing"}, {1: {}, 5: {}}); expect("what the user has taken out of the count is no match, but the build still takes it", (w_, F.states([row(1, "MATCH")], R, B)[1]), ({1: "not counted", 2: "written", 3: "matching", 5: "missing"}, "matching"))
expect("matching, written, missing, and a stand-in is never more than that", s, {1: "matching", 2: "written", 3: "missing", 5: "stand-in", 6: "written", 7: "stand-in"})
x = F.report(s, R, B); expect("the report: all and System Link by themselves, stand-ins open", ["| **All** | 1 of 6 (16.7%) | 10 of 60 (16.7%) | 2 | 20 | 0 | 0 | 3 | 30 |" in x, "| **System Link** | 1 of 3 (33.3%) | 10 of 30 (33.3%) | 1 | 10 | 0 | 0 | 1 | 10 |" in x], [True, True])
sys.exit(verdict.close(bad))
