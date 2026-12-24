"""List P5CK archives. usage: pak.py list file.pak [names.txt]
Entries store only a CRC-32 of the file name; pass known names to label them."""
import struct, sys, zlib
def entries(path):
    with open(path, "rb") as f:
        magic, off, size = struct.unpack("<4sII", f.read(12))
        if magic != b"P5CK": raise ValueError("not a P5CK archive")
        f.seek(off); d = f.read(size)
    return [struct.unpack_from("<4I", d, i) for i in range(0, size, 16)]
if __name__ == "__main__":
    names = {zlib.crc32(n.encode()): n for n in open(sys.argv[3]).read().split("\n")} if len(sys.argv) > 3 else {}
    for h, o, s, u in entries(sys.argv[2]): print(f"{h:08x} {o:#010x} {s:>9} {u:x} {names.get(h, '')}")
