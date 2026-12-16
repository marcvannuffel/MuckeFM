"""A flash with the instruments and a song in slot 1:  flash.py FW SONG.krs OUT.bin   (in the check container, from the repo's root)"""
import glob, struct, subprocess, sys, zlib
fw, song, out = sys.argv[1:4]
subprocess.run([sys.executable, "tools/check/plugflash.py", fw, out, *sorted(glob.glob("site/plugins/*.kpl"))], check=True)
s, mem = open(song, "rb").read(), bytearray(open(out, "rb").read())
h = struct.pack("<IHHIIIII", 0x5653524B, 1, 0, 1000, len(s), zlib.crc32(s), 0xFFFFFFFF, 0xFFFFFFFF)
mem[0xF8000:0xF9000] = (h + struct.pack("<I", zlib.crc32(h))).ljust(0x100, b"\xff") + s.ljust(0xF00, b"\xff")
open(out, "wb").write(mem)
