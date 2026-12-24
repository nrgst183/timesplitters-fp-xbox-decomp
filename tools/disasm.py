"""Disassemble a range of the original XBE with the XDK's own tools.

usage: python tools/disasm.py start [end]      (hex; without end, stops at the first padding after a ret)
"""
import json, os, re, struct, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); j = lambda *a: os.path.join(ROOT, *a)
def read(va, n):
    d = open(j("orig", "default.xbe"), "rb").read(); u = lambda o: struct.unpack_from("<I", d, o)[0]; base = u(0x104)
    for i in range(u(0x11C)):
        _, sva, _, raw, rs = struct.unpack_from("<5I", d, u(0x120) - base + i * 56)
        if sva <= va < sva + rs: return d[raw + va - sva:raw + min(va - sva + n, rs)]
    sys.exit("address not in the file")
def main():
    va = int(sys.argv[1], 16); end = int(sys.argv[2], 16) if len(sys.argv) > 2 else None; code = read(va, end - va if end else 0x4000)
    obj = j("build", f"disasm.{os.getpid()}.obj"); xdk = json.load(open(j("config", "local.json")))["xdk"]
    head = struct.pack("<HHIIIHH", 0x14C, 1, 0, 60 + len(code), 1, 0, 0) + struct.pack("<8s6IHHI", b".text", 0, 0, len(code), 60, 0, 0, 0, 0, 0x60500020)
    with open(obj, "wb") as f: f.write(head + code + struct.pack("<8sIhHBB", b"_f", 0, 1, 0x20, 2, 0) + struct.pack("<I", 4))
    try:
        b = os.path.join(xdk, "bin"); env = dict(os.environ, PATH=os.path.join(b, "vc71") + ";" + b + ";" + os.environ["PATH"])
        out = subprocess.run([os.path.join(b, "vc71", "Link.Exe"), "-dump", "-disasm", obj], env=env, capture_output=True, text=True).stdout
    finally: os.remove(obj)
    ended = False
    for line in out.splitlines():
        m = re.match(r"\s+([0-9A-F]{8}): (.*)", line)
        if m:
            t = m.group(2)
            if ended and not end and re.search(r"\s(int\s+3|nop)\s*$", t): break
            t = re.sub(r"(\s(?:j\w+|call)\s+)([0-9A-F]{8})$", lambda k: k.group(1) + f"{(int(k.group(2), 16) + va) & 0xFFFFFFFF:08X}", t)
            print(f"{int(m.group(1), 16) + va:06x}: {t}"); ended = bool(re.search(r"\s(ret\b.*|jmp\s.*)$", t))
        elif re.match(r"\s{12,}[0-9A-F ]+$", line): print(line)
main()
