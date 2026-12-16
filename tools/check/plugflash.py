"""A flash with MuckeFM's instruments: boot the firmware once (its flash saved), then lay the plugin images (.kpl) into the
plugins' region (0x97000.., each on a 4 KiB sector: fm1_plugins.c), as the installer's `plug` commands would.

  plugflash.py FW OUT/flash.bin site/plugins/*.kpl
"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

fw, flash, kpls = sys.argv[1], sys.argv[2], sys.argv[3:]
if os.path.exists(flash):
    os.remove(flash)
d = FM1(fw, flash)
d.wait(3000)
d.quit()
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "../../build/fune-src/tools"))
import struct, zlib
from kpl_build import HDR, HDR_FMT, HDR_KEYS, RELOC_RAM, hcrc, parse   # noqa: E402


def link(data, h, base, ram):   # as platforms/fm1hw/fm1_plugin.py link(): what the installer sends after plugput
    size = h["size"]
    img = bytearray(data[:size])
    for i in range(h["nreloc"]):
        r = struct.unpack_from("<I", data, size + 4 * i)[0]
        off = r & 0x3FFFFFFF
        struct.pack_into("<I", img, off, (struct.unpack_from("<I", img, off)[0] + (ram if r & RELOC_RAM else base)) & 0xFFFFFFFF)
    v = list(struct.unpack_from(HDR_FMT, img))
    v[HDR_KEYS.index("base")] = base
    v[HDR_KEYS.index("ram")] = ram if h["data_size"] + h["bss_size"] else 0
    v[HDR_KEYS.index("nreloc")] = 0
    v[HDR_KEYS.index("crc")] = zlib.crc32(bytes(img[HDR:]))
    struct.pack_into(HDR_FMT, img, 0, *v)
    struct.pack_into("<I", img, 60, hcrc(img))
    return bytes(img)


mem = bytearray(open(flash, "rb").read())
at, ram = 0x97000, 0x01C08000           # PL_LO; PL_RAM_AT, K_FM1_PLUG_RAM 4096 (fm1_plugins.c)
for k in kpls:
    data = open(k, "rb").read()
    h = parse(data)
    need = (h["data_size"] + h["bss_size"] + 3) & ~3
    img = link(data, h, 0x02000000 + at - 0x4000, ram if need else 0)   # FM1_XIP(off)
    assert at + len(img) <= 0xE0000 and ram + need <= 0x01C08000 + 4096
    mem[at:at + len(img)] = img
    print(f"{os.path.basename(k)}: {len(img)} bytes at {at:#x}, RAM {need} at {ram:#x}")
    at = (at + len(img) + 4095) & ~4095
    ram += need
open(flash, "wb").write(mem)
