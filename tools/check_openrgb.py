#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Plays OpenRGB 1.1's start-up questions to the firmware's own machine code (non-LTO build) and checks that its
unchecked modes[active_mode] stays in range and that every LED gets its own place in the matrix.
Needs: pip install unicorn, and a test build with symbols (never flash it):
  ./build.sh LTO_ENABLE=no MCU_LDSCRIPT=STM32F103xB, then in vial-qmk:
  arm-none-eabi-nm .build/tab_swagkeys_transition_lite_1k_vial.elf > symbols.nm
Usage: check_openrgb.py firmware.uf2 symbols.nm"""
import struct, sys
from unicorn import *
from unicorn.arm_const import *
u = open(sys.argv[1], "rb").read()
img = b"".join(u[i + 32:i + 288] for i in range(0, len(u), 512))
sym = {p[2]: int(p[0], 16) for p in map(str.split, open(sys.argv[2])) if len(p) == 3}
m = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
m.mem_map(0x08000000, 0x20000); m.mem_write(0x08004000, img); m.mem_map(0x20000000, 0x5000); m.mem_map(0x10000000, 0x1000)
n = sym["__data_end__"] - sym["__data_base__"]
m.mem_write(sym["__data_base__"], bytes(m.mem_read(sym["__textdata_base__"], n)))
def get(*data):
    buf = 0x20000100
    m.mem_write(buf, bytes(data).ljust(32, b"\0"))
    for r, v in ((UC_ARM_REG_SP, 0x20000400), (UC_ARM_REG_LR, 0x10000001), (UC_ARM_REG_R0, buf), (UC_ARM_REG_R1, 32)): m.reg_write(r, v)
    m.emu_start(sym["vialrgb_get_value"] | 1, 0x10000000, count=2_000_000)
    assert m.reg_read(UC_ARM_REG_PC) == 0x10000000, "did not return"
    return bytes(m.mem_read(buf, 32))[2:]
effects, last = [0], 0
while True:
    ids = struct.unpack("<15H", get(8, 0x42, *struct.pack("<H", last)))
    new = [i for i in ids if i != 0xFFFF]
    effects += new
    if len(new) < 15: break
    last = new[-1]
print("modes offered:", effects)
bad, seen = [], set()
for on in (0, 1):
    for qmk in range(64):                                   # every mode number that could be in saved settings
        m.mem_write(sym["rgb_matrix_config"], bytes([on | qmk << 2]))
        mode = struct.unpack_from("<H", get(8, 0x41))[0]; seen.add(mode)
        if mode >= len(effects) or effects[mode] != mode: bad.append((on, qmk, mode))
print("modes it can report:", sorted(seen), "- unsafe:", bad or "none")
count = struct.unpack_from("<H", get(8, 0x43))[0]
pos = [tuple(get(8, 0x44, i, 0)[3:5]) for i in range(count)]
missing, dup = [i for i, p in enumerate(pos) if 255 in p], len(pos) - len(set(pos))
print(f"{count} LEDs, matrix {max(r for r, _ in pos) + 1}x{max(c for _, c in pos) + 1}, without a place: {missing or 'none'}, sharing a place: {dup}")
print("spacebar row:", {c: i for i, (r, c) in enumerate(pos) if r == 5})
ok = not bad and not missing and not dup and count == 116
print("PASS" if ok else "FAIL"); sys.exit(not ok)
