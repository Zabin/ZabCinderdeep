#!/usr/bin/env python3
"""Pads the ROM and sets the GBA header complement check byte.
If a file named nintendo_logo.bin (156 bytes) sits next to this script, it is copied into the header,
which real hardware needs; emulators boot without it."""
import sys, os
p = sys.argv[1]
d = bytearray(open(p, 'rb').read())
logo = os.path.join(os.path.dirname(__file__), 'nintendo_logo.bin')
if os.path.exists(logo):
    l = open(logo, 'rb').read(); assert len(l) == 156; d[4:160] = l
chk = 0
for b in d[0xA0:0xBD]: chk = (chk - b) & 0xFF
d[0xBD] = (chk - 0x19) & 0xFF
while len(d) % 0x10000: d.append(0xFF)
open(p, 'wb').write(d)
print(f'{p}: {len(d)} bytes, header check {d[0xBD]:02X}')
