"""Small, dependency-free reader for Evermaze's legacy orthogonal TMX files."""

from __future__ import annotations

import base64
import csv
import gzip
import struct
import zlib
from dataclasses import dataclass
from pathlib import Path
from xml.etree import ElementTree


FLIP_MASK = 0xE0000000


@dataclass(frozen=True)
class TmxMap:
    path: Path
    width: int
    height: int
    layers: dict[str, tuple[int, ...]]

    def gid(self, layer: str, x: int, y: int) -> int:
        return self.layers[layer][y * self.width + x]


def _decode_layer(data: ElementTree.Element, expected: int) -> tuple[int, ...]:
    encoding = data.attrib.get("encoding")
    compression = data.attrib.get("compression")
    text = data.text or ""

    if encoding == "csv":
        values = [
            int(value.strip()) & ~FLIP_MASK
            for row in csv.reader(text.splitlines())
            for value in row
            if value.strip()
        ]
    elif encoding == "base64":
        payload = base64.b64decode("".join(text.split()))
        if compression == "zlib":
            payload = zlib.decompress(payload)
        elif compression == "gzip":
            payload = gzip.decompress(payload)
        elif compression:
            raise ValueError(f"unsupported TMX compression: {compression}")
        if len(payload) % 4:
            raise ValueError("base64 TMX layer is not a sequence of 32-bit gids")
        values = [
            gid & ~FLIP_MASK
            for (gid,) in struct.iter_unpack("<I", payload)
        ]
    else:
        raise ValueError(f"unsupported TMX layer encoding: {encoding}")

    if len(values) != expected:
        raise ValueError(f"expected {expected} gids, received {len(values)}")
    return tuple(values)


def load_tmx(path: Path) -> TmxMap:
    root = ElementTree.parse(path).getroot()
    if root.attrib.get("orientation") != "orthogonal":
        raise ValueError(f"{path}: only orthogonal TMX maps are supported")

    width = int(root.attrib["width"])
    height = int(root.attrib["height"])
    if width <= 0 or height <= 0:
        raise ValueError(f"{path}: invalid map dimensions")

    layers: dict[str, tuple[int, ...]] = {}
    for layer in root.findall("layer"):
        name = layer.attrib.get("name", "")
        if not name or name in layers:
            raise ValueError(f"{path}: missing or duplicate layer name")
        data = layer.find("data")
        if data is None:
            raise ValueError(f"{path}: layer {name} has no data")
        layers[name] = _decode_layer(data, width * height)

    return TmxMap(path=path, width=width, height=height, layers=layers)
