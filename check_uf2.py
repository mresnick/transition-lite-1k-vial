#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Refuse a UF2 that could touch the bootloader or that the bootloader would not start."""
import struct, sys
FAMILY, APP, EEPROM = 0x5EE21072, 0x08004000, 0x0801E000  # STM32F1, app start, emulated EEPROM
d = open(sys.argv[1], "rb").read()
assert d and len(d) % 512 == 0, "not whole UF2 blocks"
img, n = {}, len(d) // 512
for i in range(n):
    b = d[i * 512:(i + 1) * 512]
    m0, m1, flags, addr, size, no, total, fam = struct.unpack("<8I", b[:32])
    assert (m0, m1, struct.unpack("<I", b[508:])[0]) == (0x0A324655, 0x9E5D5157, 0x0AB16F30), f"bad magic {i}"
    assert flags & 0x2000 and fam == FAMILY, f"wrong chip family {fam:#x}"
    assert no == i and total == n and size == 256 and addr % 256 == 0, f"bad block {i}"
    assert APP <= addr and addr + size <= EEPROM, f"block {i} at {addr:#x} is outside the app area"
    img[addr] = b[32:32 + size]
assert sorted(img) == list(range(APP, APP + 256 * n, 256)), "gap or overlap"
sp, reset = struct.unpack("<2I", img[APP][:8])
assert sp & 0x2FFE0000 == 0x20000000 and sp <= 0x20005000, f"bad stack pointer {sp:#x}"
assert reset & 1 and APP < reset < APP + 256 * n, f"bad reset vector {reset:#x}"
print(f"OK: {n} blocks, {APP:#x}-{APP + 256 * n:#x}, stack {sp:#x}, reset {reset:#x}")
