# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the layout resolver with a synthetic image and optionally a local client."""
import argparse
import struct
import subprocess
from pathlib import Path


def fixture(base, manager=0x3400, history=0x1100, table=0x2080):
    """Minimal mock sections. All offsets are relative to the mock base."""
    buf = bytearray(0x4000)

    def put(offset, data):
        buf[offset:offset + len(data)] = data

    def request(site, vtable, locator, descriptor, name, suffix):
        put(vtable - 4, struct.pack("<III", base + locator, base + 0x1500, base + 0x1600))
        put(locator + 12, struct.pack("<I", base + descriptor))
        put(descriptor + 8, name + b"\0")
        prefix = b"\xc7\x00" + struct.pack("<I", base + vtable) + bytes.fromhex(suffix)
        delta = 0x1300 - (site + len(prefix) + 9)
        put(site, prefix + struct.pack("<IBi", base + manager, 0xE8, delta))

    request(history, table, 0x2200, 0x3100, b".?AVCQueueHistoryEntryRequest@@",
            "89 48 10 89 50 14 eb 02 33 c0 57 6a 01 50 b9")
    request(0x1200, 0x2100, 0x2300, 0x3200, b".?AVCCommunityMapSPQuickplayRequest@@",
            "eb 02 33 c0 6a 01 50 b9")
    put(0x1300, bytes.fromhex("55 8b ec 83 c1 70 5d e9") + struct.pack("<i", 0x1400 - 0x130C))
    put(0x147B, bytes.fromhex("8b 46 60 57 8b 7e 68 8d 57 01"))
    put(0x1497, bytes.fromhex("ff 46 68 8b 46 68 8b 4e 5c 2b c7 48 89 4e 6c"))
    put(0x14C2, bytes.fromhex("8b 46 5c 89 1c b8"))
    return buf


def resolve(tool, buf, base, sections):
    args = [base]
    for offset, size in sections:
        args.extend([base + offset, size])
    output = subprocess.check_output([tool, *map(str, args)], input=buf)
    return tuple(int(address, 16) for address in output.split())


def synthetic(tool):
    base = 0x10000000
    sections = [(0x1000, 0x1000), (0x2000, 0x1000), (0x3000, 0x1000)]

    def check(label, image, expected=(0, 0), address=base):
        result = resolve(tool, image, address, sections)
        if result != expected:
            raise ValueError(f"{label}: expected {expected}, got {result}")

    original = fixture(base)
    check("baseline", original, (base + 0x34CC, base + 0x2080))
    alt = 0x67000000
    check("rebased", fixture(alt), (alt + 0x34CC, alt + 0x2080), alt)
    moved = fixture(base, manager=0x3600, history=0x1800, table=0x2400)
    check("moved", moved, (base + 0x36CC, base + 0x2400))
    check("missing both", bytes(len(original)))
    check("unaligned manager", fixture(base, manager=0x3401))
    check("truncated manager", fixture(base, manager=0x3FF0))
    check("invalid table", fixture(base, table=0x2000))
    for start, size in [(0x1100, 30), (0x1200, 23)]:
        ambiguous = original.copy()
        ambiguous[0x1900:0x1900 + size] = original[start:start + size]
        check(f"ambiguous {start:x}", ambiguous)
    # Alter one independent invariant at a time.
    for offset in (0x1100, 0x1200, 0x1115, 0x120E, 0x111A, 0x1213, 0x1305,
                   0x1481, 0x14A5, 0x14C4, 0x2200, 0x3108, 0x3208):
        broken = original.copy()
        broken[offset] ^= 1
        check(f"changed byte {offset:x}", broken)
    print("Synthetic layout tests passed")


def real(tool, path):
    import pefile

    with pefile.PE(str(path)) as pe:
        by_name = {s.Name.rstrip(b"\0"): (s.VirtualAddress, s.Misc_VirtualSize)
                   for s in pe.sections}
        sections = [by_name[key] for key in (b".text", b".rdata", b".data")]
        base = pe.OPTIONAL_HEADER.ImageBase
        result = resolve(tool, pe.get_memory_mapped_image(), base, sections)
        if len(result) != 2 or not all(result):
            raise ValueError("Unsupported client layout")
        offsets = tuple(address - base for address in result)
        alt = 0x67000000 if base != 0x67000000 else 0x10000000
        pe.relocate_image(alt)
        moved = resolve(tool, pe.get_memory_mapped_image(), alt, sections)
        if moved != tuple(alt + offset for offset in offsets):
            raise ValueError("Rebased image resolved inconsistently")
        print("Local client and relocation passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tool", type=Path)
    parser.add_argument("--client", type=Path)
    args = parser.parse_args()
    tool = args.tool.resolve()
    synthetic(tool)
    if args.client:
        real(tool, args.client)
