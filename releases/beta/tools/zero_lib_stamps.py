#!/usr/bin/env python3
"""zero_lib_stamps.py LIB: zero the time stamps LIB.EXE writes into an import
library, so the file is byte-stable (the build tool input, not the game exe):
the date field of every archive member header, the TimeDateStamp of COFF
members (descriptor, null thunk, null descriptor) and of short import members,
and the time stamp of the linker members' header (same field)."""
import sys, struct
p = sys.argv[1]
d = bytearray(open(p, 'rb').read())
assert d[:8] == b'!<arch>\n'
pos = 8; n = 0
while pos + 60 <= len(d):
    hdr = pos
    size = int(d[hdr + 48:hdr + 58].decode('ascii').strip())
    d[hdr + 16:hdr + 28] = b'0'.ljust(12)          # member date
    body = hdr + 60
    name = d[hdr:hdr + 16].decode('latin1').strip()
    if name not in ('/', '//'):
        sig1, sig2 = struct.unpack_from('<HH', d, body)
        if sig1 == 0 and sig2 == 0xFFFF:                  # short import: TimeDateStamp at +8
            struct.pack_into('<I', d, body + 8, 0)
        elif sig1 == 0x14C:                               # COFF i386 object: +4
            struct.pack_into('<I', d, body + 4, 0)
    n += 1
    pos = body + size + (size & 1)
open(p, 'wb').write(bytes(d))
print('%d members' % n)
