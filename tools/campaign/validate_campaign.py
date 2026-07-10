#!/usr/bin/env python3
"""Validate the authoritative Escape manifest, navigation files, and TMX annotations."""

from __future__ import annotations

import argparse
import json
from collections import deque
from pathlib import Path
from xml.etree import ElementTree

from import_legacy_tmx import CONNECTIONS, DIRECTIONS
from tmx import load_tmx


Point = tuple[int, int]


def parse_point(value: object, context: str) -> Point:
    if not isinstance(value, dict) or set(value) != {"x", "y"}:
        raise ValueError(f"{context}: expected x/y object")
    x, y = value["x"], value["y"]
    if not isinstance(x, int) or not isinstance(y, int):
        raise ValueError(f"{context}: coordinates must be integers")
    return x, y


def nav_graph(nav: dict[str, object], context: str) -> dict[Point, set[Point]]:
    width = nav.get("width")
    height = nav.get("height")
    rows = nav.get("rows")
    if not isinstance(width, int) or not isinstance(height, int):
        raise ValueError(f"{context}: invalid dimensions")
    if not isinstance(rows, list) or len(rows) != height:
        raise ValueError(f"{context}: row count does not match height")

    masks: list[list[int]] = []
    for y, row in enumerate(rows):
        if not isinstance(row, str) or len(row) != width:
            raise ValueError(f"{context}: row {y} does not match width")
        try:
            masks.append([int(character, 16) for character in row])
        except ValueError as error:
            raise ValueError(f"{context}: row {y} contains a non-hex mask") from error

    graph: dict[Point, set[Point]] = {}
    for y, row in enumerate(masks):
        for x, mask in enumerate(row):
            if mask == 0:
                continue
            point = (x, y)
            graph[point] = set()
            for _, (dx, dy, _, bit) in DIRECTIONS.items():
                if not mask & bit:
                    continue
                neighbor = (x + dx, y + dy)
                nx, ny = neighbor
                if not (0 <= nx < width and 0 <= ny < height):
                    raise ValueError(f"{context}: {point} connects outside the map")
                opposite_bit = {
                    1: 4,
                    2: 8,
                    4: 1,
                    8: 2,
                }[bit]
                if not masks[ny][nx] & opposite_bit:
                    raise ValueError(
                        f"{context}: non-reciprocal connection {point} -> {neighbor}"
                    )
                graph[point].add(neighbor)
    return graph


def shortest_distance(graph: dict[Point, set[Point]], start: Point, end: Point) -> int | None:
    queue = deque([start])
    distance = {start: 0}
    while queue:
        point = queue.popleft()
        if point == end:
            return distance[point]
        for neighbor in graph[point]:
            if neighbor not in distance:
                distance[neighbor] = distance[point] + 1
                queue.append(neighbor)
    return None


def properties_for(root: ElementTree.Element) -> dict[str, str]:
    properties = root.find("properties")
    if properties is None:
        return {}
    return {
        item.attrib["name"]: item.attrib.get("value", item.text or "")
        for item in properties.findall("property")
    }


def validate_tmx(
    path: Path,
    level_id: str,
    chapter: int,
    order: int,
    player: Point,
    exit_point: Point,
    enemies: list[Point],
) -> None:
    tmx = load_tmx(path)
    if set(tmx.layers) != {"spawn_layer", "ui_layer"}:
        raise ValueError(f"{path}: expected spawn_layer and ui_layer")
    unknown = sorted(
        {
            gid
            for gid in tmx.layers["ui_layer"]
            if gid != 0 and gid not in CONNECTIONS
        }
    )
    if unknown:
        raise ValueError(f"{path}: unknown gids {unknown}")

    root = ElementTree.parse(path).getroot()
    properties = properties_for(root)
    expected = {
        "evermaze.id": level_id,
        "evermaze.chapter": str(chapter),
        "evermaze.order": str(order),
    }
    if any(properties.get(key) != value for key, value in expected.items()):
        raise ValueError(f"{path}: missing or incorrect Evermaze properties")

    group = next(
        (
            item
            for item in root.findall("objectgroup")
            if item.attrib.get("name") == "evermaze_annotations"
        ),
        None,
    )
    if group is None:
        raise ValueError(f"{path}: missing evermaze_annotations")
    tile_width = int(root.attrib["tilewidth"])
    tile_height = int(root.attrib["tileheight"])
    annotated: dict[str, list[Point]] = {"player": [], "exit": [], "llurker": []}
    for item in group.findall("object"):
        kind = item.attrib.get("type", "")
        if kind in annotated:
            annotated[kind].append(
                (
                    int(float(item.attrib["x"])) // tile_width,
                    int(float(item.attrib["y"])) // tile_height,
                )
            )
    if annotated["player"] != [player]:
        raise ValueError(f"{path}: player annotation mismatch")
    if annotated["exit"] != [exit_point]:
        raise ValueError(f"{path}: exit annotation mismatch")
    if annotated["llurker"] != enemies:
        raise ValueError(f"{path}: llurker annotation mismatch")


def validate(root: Path) -> None:
    manifest_path = root / "Content/campaign/escape.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if manifest.get("schemaVersion") != 1 or manifest.get("mode") != "escape":
        raise ValueError(f"{manifest_path}: unsupported manifest schema")
    if manifest.get("chapterCount") != 13:
        raise ValueError(f"{manifest_path}: expected 13 chapters")
    levels = manifest.get("levels")
    if not isinstance(levels, list) or len(levels) != 39:
        raise ValueError(f"{manifest_path}: expected 39 levels")

    seen: set[str] = set()
    for index, level in enumerate(levels, start=1):
        if not isinstance(level, dict):
            raise ValueError(f"level {index}: expected object")
        level_id = level.get("id")
        expected_id = f"escape-{index:02d}"
        if level_id != expected_id or level_id in seen:
            raise ValueError(f"level {index}: expected unique id {expected_id}")
        seen.add(level_id)
        chapter = level.get("chapter")
        order = level.get("order")
        if chapter != (index - 1) // 3 + 1 or order != index:
            raise ValueError(f"{level_id}: invalid chapter/order")

        map_path = root / "Content" / str(level.get("mapPath", ""))
        source_path = root / str(level.get("sourceTmx", ""))
        if not map_path.is_file() or not source_path.is_file():
            raise ValueError(f"{level_id}: missing map or normalized TMX")
        nav = json.loads(map_path.read_text(encoding="utf-8"))
        if nav.get("schemaVersion") != 1 or nav.get("id") != level_id:
            raise ValueError(f"{map_path}: schema/id mismatch")
        graph = nav_graph(nav, str(map_path))
        if not graph:
            raise ValueError(f"{level_id}: empty maze")

        player = parse_point(level.get("playerSpawn"), f"{level_id}.playerSpawn")
        exit_point = parse_point(level.get("exit"), f"{level_id}.exit")
        enemy_values = level.get("llurkerSpawns")
        if not isinstance(enemy_values, list):
            raise ValueError(f"{level_id}: llurkerSpawns must be an array")
        enemies = [
            parse_point(value, f"{level_id}.llurkerSpawns")
            for value in enemy_values
        ]
        points = [player, exit_point, *enemies]
        if len(points) != len(set(points)):
            raise ValueError(f"{level_id}: spawn and exit coordinates must be unique")
        if any(point not in graph for point in points):
            raise ValueError(f"{level_id}: spawn or exit is not traversable")

        shortest = shortest_distance(graph, player, exit_point)
        if shortest is None:
            raise ValueError(f"{level_id}: exit is unreachable")
        if level.get("shortestPath") != shortest:
            raise ValueError(f"{level_id}: recorded shortest path is incorrect")
        two_star = level.get("twoStarMs")
        three_star = level.get("threeStarMs")
        if (
            not isinstance(two_star, int)
            or not isinstance(three_star, int)
            or three_star <= 0
            or two_star <= three_star
        ):
            raise ValueError(f"{level_id}: invalid star thresholds")

        connected = shortest_distance(graph, player, next(reversed(sorted(graph))))
        if connected is None:
            raise ValueError(f"{level_id}: maze contains unreachable cells")
        reachable = {player}
        queue = deque([player])
        while queue:
            for neighbor in graph[queue.popleft()]:
                if neighbor not in reachable:
                    reachable.add(neighbor)
                    queue.append(neighbor)
        if len(reachable) != len(graph):
            raise ValueError(f"{level_id}: maze is disconnected")

        validate_tmx(
            source_path,
            level_id,
            chapter,
            order,
            player,
            exit_point,
            enemies,
        )

    print("Validated 39 Escape levels across 13 chapters.")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--root",
        type=Path,
        default=Path(__file__).resolve().parents[2],
    )
    args = parser.parse_args()
    try:
        validate(args.root)
    except (OSError, ValueError, json.JSONDecodeError) as error:
        print(f"campaign validation failed: {error}")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
