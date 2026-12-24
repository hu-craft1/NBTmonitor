# SPDX-License-Identifier: GPL-3.0-only
# the same pixels in fewer bytes: the rows of a PNG filtered and deflated a few ways, the shortest one kept
import io
import struct
import zlib

from PIL import Image, ImageChops


def chunks(png):
    at = 8
    while at < len(png):
        size = struct.unpack(">I", png[at:at+4])[0]
        yield png[at+4:at+8], png[at+8:at+8+size]
        at += 12 + size


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def deflated(data, strategy):
    packer = zlib.compressobj(9, zlib.DEFLATED, 15, 9, strategy)
    return packer.compress(data) + packer.flush()


# the rows without a filter and with the one that keeps the difference to the row above
def filtered(rows, stride, height):
    grid = Image.frombytes("L", (stride, height), rows)
    above = Image.new("L", grid.size)
    above.paste(grid.crop((0, 0, stride, height - 1)), (0, 1))
    for mark, data in ((b"\0", rows), (b"\2", ImageChops.subtract_modulo(grid, above).tobytes())):
        yield b"".join(mark + data[y*stride:(y+1)*stride] for y in range(height))


def smaller(png):
    parts = list(chunks(png))
    width, height, depth, colour = struct.unpack(">IIBB", parts[0][1][:10])
    image = Image.open(io.BytesIO(png))
    rows = image.tobytes("raw", f"P;{depth}") if colour == 3 and depth < 8 else image.tobytes()
    stride = len(rows) // height
    best = min((deflated(lines, strategy) for lines in filtered(rows, stride, height)
                for strategy in (zlib.Z_DEFAULT_STRATEGY, zlib.Z_FILTERED)), key=len)
    others = b"".join(chunk(kind, data) for kind, data in parts if kind not in (b"IDAT", b"IEND"))
    packed = png[:8] + others + chunk(b"IDAT", best) + chunk(b"IEND", b"")
    if len(packed) >= len(png):
        return png
    assert Image.open(io.BytesIO(packed)).tobytes() == image.tobytes(), "the packed image lost pixels"
    return packed
