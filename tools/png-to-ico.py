#!/usr/bin/env python3
"""Junta PNGs quadrados em um .ico do Windows (cada imagem entra como PNG, sem recompressão).

Uso: tools/png-to-ico.py saida.ico icone16.png icone32.png ...
"""
import struct
import sys

PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
HEADER_SIZE = 6
ENTRY_SIZE = 16
MAX_ICO_SIDE = 256  # no .ico, 256 é gravado como 0


def png_side(data: bytes, path: str) -> int:
    if not data.startswith(PNG_SIGNATURE):
        sys.exit(f"{path}: não é um PNG")
    width, height = struct.unpack(">II", data[16:24])
    if width != height or width > MAX_ICO_SIDE:
        sys.exit(f"{path}: precisa ser quadrado e ter até {MAX_ICO_SIDE} px ({width}x{height})")
    return width


def build_ico(images: list[bytes], sides: list[int]) -> bytes:
    header = struct.pack("<HHH", 0, 1, len(images))
    offset = HEADER_SIZE + ENTRY_SIZE * len(images)
    entries = b""
    for data, side in zip(images, sides):
        stored_side = side % MAX_ICO_SIDE
        entries += struct.pack("<BBBBHHII", stored_side, stored_side, 0, 0, 1, 32, len(data), offset)
        offset += len(data)
    return header + entries + b"".join(images)


def main() -> None:
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    target, sources = sys.argv[1], sys.argv[2:]
    images = [open(path, "rb").read() for path in sources]
    sides = [png_side(data, path) for data, path in zip(images, sources)]
    with open(target, "wb") as ico:
        ico.write(build_ico(images, sides))


if __name__ == "__main__":
    main()
