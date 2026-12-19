#!/usr/bin/env python3
"""Convert the repository's 8-bit PNG heightmap to Unreal's 16-bit RAW landscape format."""

from __future__ import annotations

import argparse
import struct
import zlib
from pathlib import Path

SUPPORTED_SIZE = 2017  # 32 x 63 quads per side, plus the final vertex.


def read_png(path: Path) -> tuple[int, int, list[int]]:
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("Input must be a PNG image")
    pos = 8
    width = height = bit_depth = color_type = None
    compressed = bytearray()
    while pos < len(data):
        length = struct.unpack_from(">I", data, pos)[0]
        kind = data[pos + 4 : pos + 8]
        chunk = data[pos + 8 : pos + 8 + length]
        pos += length + 12
        if kind == b"IHDR":
            width, height, bit_depth, color_type, compression, filtering, interlace = struct.unpack(">IIBBBBB", chunk)
            if compression or filtering or interlace:
                raise ValueError("Only standard non-interlaced PNGs are supported")
        elif kind == b"IDAT":
            compressed.extend(chunk)
        elif kind == b"IEND":
            break

    if bit_depth != 8 or color_type not in (0, 2, 4, 6):
        raise ValueError("Expected an 8-bit grayscale, RGB, grayscale-alpha, or RGBA PNG")
    channels = {0: 1, 2: 3, 4: 2, 6: 4}[color_type]
    stride = width * channels
    raw = zlib.decompress(compressed)
    rows: list[bytearray] = []
    offset = 0
    previous = bytearray(stride)
    for _ in range(height):
        filter_type = raw[offset]
        encoded = raw[offset + 1 : offset + 1 + stride]
        offset += stride + 1
        row = bytearray(stride)
        for i, value in enumerate(encoded):
            left = row[i - channels] if i >= channels else 0
            above = previous[i]
            upper_left = previous[i - channels] if i >= channels else 0
            if filter_type == 1:
                predictor = left
            elif filter_type == 2:
                predictor = above
            elif filter_type == 3:
                predictor = (left + above) // 2
            elif filter_type == 4:
                p = left + above - upper_left
                distances = (abs(p - left), abs(p - above), abs(p - upper_left))
                predictor = (left, above, upper_left)[distances.index(min(distances))]
            elif filter_type == 0:
                predictor = 0
            else:
                raise ValueError(f"Unsupported PNG filter: {filter_type}")
            row[i] = (value + predictor) & 255
        rows.append(row)
        previous = row

    samples = [rows[y][x * channels] for y in range(height) for x in range(width)]
    return width, height, samples


def resample(source: list[int], width: int, height: int, size: int) -> list[int]:
    output = [0] * (size * size)
    for y in range(size):
        source_y = y * (height - 1) / (size - 1)
        top = int(source_y)
        bottom = min(top + 1, height - 1)
        fy = source_y - top
        for x in range(size):
            source_x = x * (width - 1) / (size - 1)
            left = int(source_x)
            right = min(left + 1, width - 1)
            fx = source_x - left
            upper = source[top * width + left] * (1 - fx) + source[top * width + right] * fx
            lower = source[bottom * width + left] * (1 - fx) + source[bottom * width + right] * fx
            output[y * size + x] = round((upper * (1 - fy) + lower * fy) * 257)
    return output


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", nargs="?", type=Path, default=Path("assets/heightmap.png"))
    parser.add_argument("destination", nargs="?", type=Path, default=Path("Unreal/OffeneWeite/Content/Import/OffeneWeite_2017.r16"))
    args = parser.parse_args()
    width, height, samples = read_png(args.source)
    converted = resample(samples, width, height, SUPPORTED_SIZE)
    args.destination.parent.mkdir(parents=True, exist_ok=True)
    with args.destination.open("wb") as output:
        for value in converted:
            output.write(struct.pack("<H", value))
    print(f"Created {args.destination}: {SUPPORTED_SIZE} x {SUPPORTED_SIZE}, 16-bit little-endian RAW")
    print("Landscape import scale: X 228.67 cm, Y 226.19 cm, Z about 18.79 (96.2 m relief)")


if __name__ == "__main__":
    main()
