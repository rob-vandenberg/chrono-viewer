# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono Viewer, a picture viewer.
# Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
#
# --- Version ------------------------------------------------------------
# make_samples.py 1.0.0
#
# --- Version history ----------------------------------------------------
# v1.0.0: Initial release
#
# Makes one small sample picture of every format a release ships (REQUIREMENTS.md 4.1.0), into this folder. The
# release build opens each of them in bare containers to find a picture reader left out of a package (17.1.3.2.3).
# The pictures are made once and kept in the project; run this again only to make them again:
#     python3 tests/formats/make_samples.py
# Pillow writes the formats it can; the rest are written here byte by byte from each format's own description, since
# no common tool writes them. Every picture is the same 8 by 8 gradient.
import io
import struct
import zipfile
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
SIDE = 8


def colour(x, y):
    return (x * 32, y * 32, 128)


def picture(mode="RGB"):
    made = Image.new("RGB", (SIDE, SIDE))
    for y in range(SIDE):
        for x in range(SIDE):
            made.putpixel((x, y), colour(x, y))
    return made.convert(mode)


def png_bytes():
    out = io.BytesIO()
    picture().save(out, "PNG")
    return out.getvalue()


def with_pillow():
    picture().save(HERE / "sample.jpg", "JPEG", quality=95)
    picture().save(HERE / "sample.png", "PNG")
    picture().save(HERE / "sample.bmp", "BMP")
    picture("P").save(HERE / "sample.gif", "GIF")
    picture().save(HERE / "sample.ico", "ICO", sizes=[(SIDE, SIDE)])
    picture("1").save(HERE / "sample.pbm", "PPM")
    picture("L").save(HERE / "sample.pgm", "PPM")
    picture().save(HERE / "sample.ppm", "PPM")
    picture("1").save(HERE / "sample.xbm", "XBM")
    picture().save(HERE / "sample.tif", "TIFF")
    picture().save(HERE / "sample.webp", "WEBP", lossless=True)
    picture().save(HERE / "sample.tga", "TGA")
    Image.new("RGB", (16, 16), (0, 96, 192)).save(HERE / "sample.icns", "ICNS")
    picture("RGBA").save(HERE / "sample.dds", "DDS")
    picture().save(HERE / "sample.qoi", "QOI")
    picture().save(HERE / "sample.pcx", "PCX")


def xpm():
    rows = ['"%d %d 2 1",' % (SIDE, SIDE), '"a c #0060C0",', '"b c #FFFFFF",']
    for y in range(SIDE):
        rows.append('"' + "".join("a" if (x + y) % 2 else "b" for x in range(SIDE)) + '",')
    rows[-1] = rows[-1].rstrip(",")
    (HERE / "sample.xpm").write_text("/* XPM */\nstatic char *sample[] = {\n" + "\n".join(rows) + "\n};\n")


def wbmp():
    # Type 0, a fixed header of 0, the width and the height (each under 128, so one byte), then one bit a pixel.
    data = bytes([0, 0, SIDE, SIDE]) + bytes([0b10101010 if y % 2 else 0b01010101 for y in range(SIDE)])
    (HERE / "sample.wbmp").write_bytes(data)


def svg():
    (HERE / "sample.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="8" height="8" viewBox="0 0 8 8">'
        '<rect width="8" height="8" fill="#0060c0"/><circle cx="4" cy="4" r="3" fill="#ffffff"/></svg>\n'
    )


def sun_raster():
    # A standard Sun raster: eight big-endian words, then blue, green, red for every pixel, rows padded to even.
    pixels = b"".join(bytes(reversed(colour(x, y))) for y in range(SIDE) for x in range(SIDE))
    header = struct.pack(">8I", 0x59A66A95, SIDE, SIDE, 24, len(pixels), 1, 0, 0)
    (HERE / "sample.ras").write_bytes(header + pixels)


def psd():
    # Version 1, three channels, 8 bits, RGB; no colour table, no resources, no layers; the picture uncompressed,
    # one channel after the other.
    header = b"8BPS" + struct.pack(">H6xHIIHH", 1, 3, SIDE, SIDE, 8, 3)
    empty = struct.pack(">I", 0)
    planes = b"".join(bytes(colour(x, y)[channel] for y in range(SIDE) for x in range(SIDE)) for channel in range(3))
    (HERE / "sample.psd").write_bytes(header + empty + empty + empty + struct.pack(">H", 0) + planes)


def xcf():
    # The first XCF version: one RGB layer of one tile, compressed the way GIMP itself writes it (RLE, one channel
    # after the other; each channel here one literal run of its 64 bytes).
    def text(value):
        raw = value.encode() + b"\0"
        return struct.pack(">I", len(raw)) + raw

    def prop(kind, payload):
        return struct.pack(">II", kind, len(payload)) + payload

    PROP_END, PROP_OPACITY, PROP_VISIBLE, PROP_OFFSETS, PROP_COMPRESSION = 0, 6, 8, 15, 17
    image = b"gimp xcf file\0" + struct.pack(">III", SIDE, SIDE, 0)
    image += prop(PROP_COMPRESSION, bytes([1])) + prop(PROP_END, b"")
    layer_at = len(image) + 4 * 2 + 4  # after one layer pointer, its end, and the end of the channels
    layer = struct.pack(">III", SIDE, SIDE, 0) + text("Background")
    layer += prop(PROP_OPACITY, struct.pack(">I", 255)) + prop(PROP_VISIBLE, struct.pack(">I", 1))
    layer += prop(PROP_OFFSETS, struct.pack(">ii", 0, 0)) + prop(PROP_END, b"")
    hierarchy_at = layer_at + len(layer) + 8
    layer += struct.pack(">II", hierarchy_at, 0)
    hierarchy = struct.pack(">III", SIDE, SIDE, 3)
    level_at = hierarchy_at + len(hierarchy) + 8
    hierarchy += struct.pack(">II", level_at, 0)
    level = struct.pack(">II", SIDE, SIDE)
    tile_at = level_at + len(level) + 8
    level += struct.pack(">II", tile_at, 0)
    tile = b"".join(
        bytes([256 - SIDE * SIDE]) + bytes(colour(x, y)[channel] for y in range(SIDE) for x in range(SIDE))
        for channel in range(3)
    )
    image += struct.pack(">III", layer_at, 0, 0)
    (HERE / "sample.xcf").write_bytes(image + layer + hierarchy + level + tile)


def exr():
    # A scanline OpenEXR without compression: channels B, G, R in 32-bit floats, one scanline a block.
    def attribute(name, kind, value):
        return name.encode() + b"\0" + kind.encode() + b"\0" + struct.pack("<i", len(value)) + value

    channels = b"".join(c.encode() + b"\0" + struct.pack("<iB3xii", 2, 0, 1, 1) for c in "BGR") + b"\0"
    window = struct.pack("<4i", 0, 0, SIDE - 1, SIDE - 1)
    header = struct.pack("<ii", 20000630, 2)
    header += attribute("channels", "chlist", channels)
    header += attribute("compression", "compression", bytes([0]))
    header += attribute("dataWindow", "box2i", window)
    header += attribute("displayWindow", "box2i", window)
    header += attribute("lineOrder", "lineOrder", bytes([0]))
    header += attribute("pixelAspectRatio", "float", struct.pack("<f", 1.0))
    header += attribute("screenWindowCenter", "v2f", struct.pack("<ff", 0.0, 0.0))
    header += attribute("screenWindowWidth", "float", struct.pack("<f", 1.0))
    header += b"\0"
    blocks = []
    for y in range(SIDE):
        data = b""
        for channel in (2, 1, 0):  # B, G, R
            data += b"".join(struct.pack("<f", colour(x, y)[channel] / 255.0) for x in range(SIDE))
        blocks.append(struct.pack("<ii", y, len(data)) + data)
    offsets = b""
    at = len(header) + 8 * SIDE
    for block in blocks:
        offsets += struct.pack("<Q", at)
        at += len(block)
    (HERE / "sample.exr").write_bytes(header + offsets + b"".join(blocks))


def zipped(name, mimetype, extra):
    with zipfile.ZipFile(HERE / name, "w") as archive:
        archive.writestr(zipfile.ZipInfo("mimetype"), mimetype)  # first, and stored, as both formats ask
        for inside, data in extra.items():
            archive.writestr(inside, data, compress_type=zipfile.ZIP_DEFLATED)


def kra_and_ora():
    merged = png_bytes()
    zipped("sample.kra", "application/x-krita", {"mergedimage.png": merged})
    stack = (
        '<?xml version="1.0" encoding="UTF-8"?>\n<image w="8" h="8"><stack>'
        '<layer name="Background" src="data/layer.png"/></stack></image>\n'
    )
    zipped("sample.ora", "image/openraster",
           {"stack.xml": stack, "data/layer.png": merged, "mergedimage.png": merged})


if __name__ == "__main__":
    with_pillow()
    xpm()
    wbmp()
    svg()
    sun_raster()
    psd()
    xcf()
    exr()
    kra_and_ora()
    print("Made:", " ".join(sorted(p.name for p in HERE.glob("sample.*"))))
