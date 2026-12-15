#!/usr/bin/env python3
"""BinHex 4.0 (.hqx) from a MacBinary file, for an old Mac (docs/NATVERK.md).

A .hqx is plain text: it keeps both forks, the type and the creator through e-mail, USB sticks
and web servers that would lose the resource fork. StuffIt Expander on the old Mac unpacks it.

    python3 tools/mac/binhex.py in.bin "Midsommarnattens tjuv" out.hqx
    python3 tools/mac/binhex.py --check out.hqx in.bin      (decodes it again and compares)
"""
import binascii
import struct
import sys

ALPHABET = b"!\"#$%&'()*+,-012345689@ABCDEFGHIJKLMNPQRSTUVXYZ[`abcdefhijklmpqr"
HEAD = b"(This file must be converted with BinHex 4.0)"
RUN = 0x90


def macbinary(data):
    """The name, type, creator, Finder flags and the two forks of a MacBinary file."""
    if data[0] != 0 or not 1 <= data[1] <= 63:
        raise SystemExit("not a MacBinary file")
    name = data[2:2 + data[1]]
    ftype, creator = data[65:69], data[69:73]
    flags = (data[73] << 8 | data[101]) & ~0x0100  # not "inited": the Finder reads the icons again
    dlen, rlen = struct.unpack(">II", data[83:91])
    rstart = 128 + ((dlen + 127) & ~127)
    return name, ftype, creator, flags, data[128:128 + dlen], data[rstart:rstart + rlen]


def crc(b):
    return struct.pack(">H", binascii.crc_hqx(b, 0))


def rle(b):
    out = bytearray()
    i, n = 0, len(b)
    while i < n:
        c = b[i]
        if c == RUN:  # the marker itself: one at a time
            out += bytes((RUN, 0))
            i += 1
            continue
        j = i
        while j < n and b[j] == c and j - i < 255:
            j += 1
        k = j - i
        out += bytes((c, RUN, k)) if k >= 4 else bytes((c,)) * k
        i = j
    return bytes(out)


def encode(name, ftype, creator, flags, data, rsrc):
    head = bytes((len(name),)) + name + b"\0" + ftype + creator + struct.pack(">HII", flags, len(data), len(rsrc))
    body = head + crc(head) + data + crc(data) + rsrc + crc(rsrc)
    packed = rle(body)
    chars = bytearray()
    for i in range(0, len(packed), 3):
        g = packed[i:i + 3]
        v = int.from_bytes(g + b"\0" * (3 - len(g)), "big")
        for k in range(len(g) + 1):
            chars.append(ALPHABET[(v >> (18 - 6 * k)) & 63])
    text = b":" + bytes(chars) + b":"
    lines = [text[i:i + 64] for i in range(0, len(text), 64)]
    return HEAD + b"\r\n\r\n" + b"\r\n".join(lines) + b"\r\n"


def decode(hqx):
    text = hqx[hqx.index(b":", hqx.index(HEAD) + len(HEAD)) + 1:]
    text = text[:text.index(b":")]
    look = {c: i for i, c in enumerate(ALPHABET)}
    sixes = [look[c] for c in text if c not in b"\r\n\t "]
    packed = bytearray()
    for i in range(0, len(sixes), 4):
        g = sixes[i:i + 4]
        v = 0
        for k in range(4):
            v = v << 6 | (g[k] if k < len(g) else 0)
        packed += v.to_bytes(3, "big")[:max(len(g) - 1, 0)]
    out, i = bytearray(), 0
    while i < len(packed):
        c = packed[i]
        if c == RUN:
            k = packed[i + 1]
            if k == 0:
                out.append(RUN)
            else:
                out += bytes((out[-1],)) * (k - 1)
            i += 2
        else:
            out.append(c)
            i += 1
    n = out[0]
    name = bytes(out[1:1 + n])
    at = 2 + n
    ftype, creator = bytes(out[at:at + 4]), bytes(out[at + 4:at + 8])
    flags, dlen, rlen = struct.unpack(">HII", out[at + 8:at + 18])
    at += 18
    assert out[at:at + 2] == crc(bytes(out[:at])), "header CRC"
    at += 2
    data = bytes(out[at:at + dlen]); at += dlen
    assert out[at:at + 2] == crc(data), "data fork CRC"
    at += 2
    rsrc = bytes(out[at:at + rlen]); at += rlen
    assert out[at:at + 2] == crc(rsrc), "resource fork CRC"
    return name, ftype, creator, flags, data, rsrc


if __name__ == "__main__":
    if sys.argv[1] == "--check":
        got = decode(open(sys.argv[2], "rb").read())
        want = macbinary(open(sys.argv[3], "rb").read())
        same = got[1:] == want[1:]
        print("same as the MacBinary file:", same, "| name", got[0].decode("mac_roman"), "| type", got[1], got[2],
              "| data", len(got[4]), "rsrc", len(got[5]))
        sys.exit(0 if same else 1)
    src, name, dst = sys.argv[1:4]
    _, ftype, creator, flags, data, rsrc = macbinary(open(src, "rb").read())
    open(dst, "wb").write(encode(name.encode("mac_roman"), ftype, creator, flags, data, rsrc))
