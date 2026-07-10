#!/usr/bin/env python3
"""Normalize the 39 authored Escape TMX maps and generate runtime navigation data."""

from __future__ import annotations

import argparse
import hashlib
import json
import math
from collections import Counter, deque
from pathlib import Path
from xml.etree import ElementTree

from tmx import TmxMap, load_tmx


CONNECTIONS: dict[int, frozenset[str]] = {
    1: frozenset("LR"),
    2: frozenset("UD"),
    3: frozenset("UDLR"),
    6: frozenset("UL"),
    7: frozenset("DL"),
    8: frozenset("DR"),
    9: frozenset("UR"),
    11: frozenset("U"),
    12: frozenset("L"),
    13: frozenset("R"),
    14: frozenset("D"),
    15: frozenset("UDLR"),
    16: frozenset("ULR"),
    17: frozenset("UDR"),
    18: frozenset("UDL"),
    19: frozenset("DLR"),
    21: frozenset("DL"),
    22: frozenset("UR"),
    24: frozenset("UL"),
    25: frozenset("DR"),
}

DIRECTIONS: dict[str, tuple[int, int, str, int]] = {
    "U": (0, -1, "D", 1),
    "R": (1, 0, "L", 2),
    "D": (0, 1, "U", 4),
    "L": (-1, 0, "R", 8),
}

Point = tuple[int, int]


def numeric_key(path: Path) -> int:
    return int(path.stem.rsplit("_", 1)[1])


def build_graph(tmx: TmxMap) -> tuple[dict[Point, set[Point]], list[str]]:
    graph: dict[Point, set[Point]] = {}
    errors: list[str] = []
    ui = tmx.layers["ui_layer"]

    for y in range(tmx.height):
        for x in range(tmx.width):
            gid = ui[y * tmx.width + x]
            if gid == 0:
                continue
            if gid not in CONNECTIONS:
                errors.append(f"unknown ui gid {gid} at ({x},{y})")
                continue

            point = (x, y)
            graph.setdefault(point, set())
            for direction in CONNECTIONS[gid]:
                dx, dy, opposite, _ = DIRECTIONS[direction]
                neighbor = (x + dx, y + dy)
                nx, ny = neighbor
                if not (0 <= nx < tmx.width and 0 <= ny < tmx.height):
                    errors.append(f"{point} gid {gid} exits the map toward {direction}")
                    continue
                neighbor_gid = ui[ny * tmx.width + nx]
                if neighbor_gid not in CONNECTIONS:
                    errors.append(
                        f"{point} gid {gid} points {direction} to invalid gid {neighbor_gid}"
                    )
                    continue
                if opposite not in CONNECTIONS[neighbor_gid]:
                    errors.append(
                        f"{point} gid {gid} points {direction} without reciprocal edge "
                        f"from {neighbor} gid {neighbor_gid}"
                    )
                    continue
                graph[point].add(neighbor)

    return graph, errors


def distances(graph: dict[Point, set[Point]], start: Point) -> dict[Point, int]:
    result = {start: 0}
    queue = deque([start])
    while queue:
        point = queue.popleft()
        for neighbor in sorted(graph[point], key=lambda item: (item[1], item[0])):
            if neighbor not in result:
                result[neighbor] = result[point] + 1
                queue.append(neighbor)
    return result


def shortest_route(
    graph: dict[Point, set[Point]], start: Point, end: Point
) -> list[Point]:
    parents: dict[Point, Point | None] = {start: None}
    queue = deque([start])
    while queue and end not in parents:
        point = queue.popleft()
        for neighbor in sorted(graph[point], key=lambda item: (item[1], item[0])):
            if neighbor not in parents:
                parents[neighbor] = point
                queue.append(neighbor)
    if end not in parents:
        return []
    route = [end]
    while route[-1] != start:
        parent = parents[route[-1]]
        if parent is None:
            return []
        route.append(parent)
    route.reverse()
    return route


def choose_route(graph: dict[Point, set[Point]]) -> tuple[Point, Point, int]:
    endpoints = sorted(point for point, edges in graph.items() if len(edges) == 1)
    candidates = endpoints if len(endpoints) >= 2 else sorted(graph)
    best: tuple[int, Point, Point] | None = None

    for start in candidates:
        lengths = distances(graph, start)
        for end in candidates:
            if end <= start or end not in lengths:
                continue
            candidate = (lengths[end], start, end)
            if best is None or candidate > best:
                best = candidate

    if best is None:
        raise ValueError("maze does not contain two connected route candidates")

    length, first, second = best
    player = max((first, second), key=lambda point: (point[1], -point[0]))
    exit_point = second if player == first else first
    return player, exit_point, length


def choose_enemies(
    graph: dict[Point, set[Point]],
    spawn_candidates: list[Point],
    player: Point,
    exit_point: Point,
    route: list[Point],
    chapter: int,
    level_order: int,
) -> list[Point]:
    if level_order == 1:
        return []
    count = 1 if chapter <= 5 else 2 if chapter <= 9 else 3
    from_player = distances(graph, player)
    from_exit = distances(graph, exit_point)
    valid = sorted(
        {
            point
            for point in spawn_candidates
            if point in graph
            and point not in {player, exit_point}
            and from_player.get(point, 0) >= 5
            and from_exit.get(point, 0) >= 3
        }
    )
    if len(valid) < count:
        valid = sorted(point for point in graph if point not in {player, exit_point})

    selected: list[Point] = []
    distance_cache = {point: distances(graph, point) for point in valid}
    while valid and len(selected) < count:
        def score(point: Point) -> tuple[float, int, int, int, int]:
            point_distances = distance_cache[point]
            intercept_margin = min(
                point_distances[route_point] * 5.5 - route_index * 2.65
                for route_index, route_point in enumerate(route)
            )
            separation = min(
                (distances(graph, chosen).get(point, 0) for chosen in selected),
                default=min(from_player.get(point, 0), from_exit.get(point, 0)),
            )
            return (
                intercept_margin,
                separation,
                min(from_player.get(point, 0), from_exit.get(point, 0)),
                -point[1],
                -point[0],
            )

        choice = max(valid, key=score)
        selected.append(choice)
        valid.remove(choice)
    return selected


def connection_rows(tmx: TmxMap) -> list[str]:
    rows: list[str] = []
    for y in range(tmx.height):
        row = []
        for x in range(tmx.width):
            gid = tmx.gid("ui_layer", x, y)
            mask = 0
            for direction in CONNECTIONS.get(gid, ()):
                mask |= DIRECTIONS[direction][3]
            row.append(format(mask, "x"))
        rows.append("".join(row))
    return rows


def point_json(point: Point) -> dict[str, int]:
    return {"x": point[0], "y": point[1]}


def write_normalized_tmx(
    source: Path,
    destination: Path,
    level_id: str,
    chapter: int,
    order: int,
    player: Point,
    exit_point: Point,
    enemies: list[Point],
) -> None:
    tree = ElementTree.parse(source)
    root = tree.getroot()

    existing_properties = root.find("properties")
    if existing_properties is not None:
        root.remove(existing_properties)
    properties = ElementTree.Element("properties")
    for name, value, kind in (
        ("evermaze.id", level_id, None),
        ("evermaze.chapter", str(chapter), "int"),
        ("evermaze.order", str(order), "int"),
    ):
        attributes = {"name": name, "value": value}
        if kind:
            attributes["type"] = kind
        ElementTree.SubElement(properties, "property", attributes)
    root.insert(0, properties)

    for tileset in root.findall("tileset"):
        image = tileset.find("image")
        if image is not None:
            image.set("source", "../../xTmx/tilesets/HuU8CDaMcCP5WClY.png")

    for group in list(root.findall("objectgroup")):
        if group.attrib.get("name") == "evermaze_annotations":
            root.remove(group)

    annotations = ElementTree.SubElement(
        root,
        "objectgroup",
        {"name": "evermaze_annotations", "visible": "0"},
    )
    tile_width = int(root.attrib["tilewidth"])
    tile_height = int(root.attrib["tileheight"])
    objects = [("player", player), ("exit", exit_point)]
    objects.extend((f"llurker-{index}", point) for index, point in enumerate(enemies, 1))
    for object_id, (name, point) in enumerate(objects, 1):
        object_type = "llurker" if name.startswith("llurker") else name
        ElementTree.SubElement(
            annotations,
            "object",
            {
                "id": str(object_id),
                "name": name,
                "type": object_type,
                "x": str(point[0] * tile_width),
                "y": str(point[1] * tile_height),
                "width": str(tile_width),
                "height": str(tile_height),
            },
        )
    root.set("nextobjectid", str(len(objects) + 1))

    ElementTree.indent(tree, space=" ")
    destination.parent.mkdir(parents=True, exist_ok=True)
    tree.write(destination, encoding="UTF-8", xml_declaration=True)


def generate(source: Path, source_output: Path, content_output: Path) -> int:
    paths = sorted(source.glob("trial_classic_*.tmx"), key=numeric_key)
    if len(paths) != 39:
        raise SystemExit(f"expected 39 maps in {source}, found {len(paths)}")

    levels: list[dict[str, object]] = []
    dimensions: list[int] = []
    for order, path in enumerate(paths, start=1):
        tmx = load_tmx(path)
        if set(tmx.layers) != {"spawn_layer", "ui_layer"}:
            raise SystemExit(f"{path}: unexpected layers {sorted(tmx.layers)}")
        if tmx.width != tmx.height:
            raise SystemExit(f"{path}: map is not square")
        dimensions.append(tmx.width)

        graph, errors = build_graph(tmx)
        if errors:
            raise SystemExit("\n".join(f"{path}: {error}" for error in errors[:20]))
        if not graph:
            raise SystemExit(f"{path}: map has no traversable cells")
        reachable = distances(graph, next(iter(graph)))
        if len(reachable) != len(graph):
            raise SystemExit(
                f"{path}: map has {len(graph) - len(reachable)} unreachable cells"
            )

        chapter = (order - 1) // 3 + 1
        level_id = f"escape-{order:02d}"
        player, exit_point, shortest_path = choose_route(graph)
        route = shortest_route(graph, player, exit_point)
        if len(route) != shortest_path + 1:
            raise SystemExit(f"{path}: failed to reconstruct shortest route")
        spawn_candidates = [
            (x, y)
            for y in range(tmx.height)
            for x in range(tmx.width)
            if tmx.gid("spawn_layer", x, y) == 5
        ]
        enemies = choose_enemies(
            graph,
            spawn_candidates,
            player,
            exit_point,
            route,
            chapter,
            order,
        )

        turns_allowance = max(3.0, shortest_path * 0.065)
        three_star_ms = int(
            math.ceil((shortest_path / 5.5 + turns_allowance) / 1.0) * 1000
        )
        two_star_ms = int(math.ceil(three_star_ms * 1.5 / 1000.0) * 1000)
        source_tmx = source_output / f"{level_id}.tmx"
        map_path = content_output / f"{level_id}.json"

        write_normalized_tmx(
            path,
            source_tmx,
            level_id,
            chapter,
            order,
            player,
            exit_point,
            enemies,
        )
        navigation = {
            "schemaVersion": 1,
            "id": level_id,
            "sourceSha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            "width": tmx.width,
            "height": tmx.height,
            "rows": connection_rows(tmx),
        }
        map_path.parent.mkdir(parents=True, exist_ok=True)
        map_path.write_text(json.dumps(navigation, indent=2) + "\n", encoding="utf-8")

        levels.append(
            {
                "id": level_id,
                "chapter": chapter,
                "order": order,
                "mapPath": f"campaign/maps/escape/{level_id}.json",
                "sourceTmx": f"CampaignSource/escape/{level_id}.tmx",
                "playerSpawn": point_json(player),
                "exit": point_json(exit_point),
                "llurkerSpawns": [point_json(point) for point in enemies],
                "shortestPath": shortest_path,
                "twoStarMs": two_star_ms,
                "threeStarMs": three_star_ms,
            }
        )
        print(
            f"{level_id}: {tmx.width}x{tmx.height}, route {shortest_path}, "
            f"{len(enemies)} llurker(s), {three_star_ms}/{two_star_ms} ms"
        )

    expected_dimensions = [size for size in range(15, 40, 2) for _ in range(3)]
    if dimensions != expected_dimensions:
        raise SystemExit(f"unexpected dimension progression: {dimensions}")

    manifest = {
        "schemaVersion": 1,
        "mode": "escape",
        "chapterCount": 13,
        "levels": levels,
    }
    manifest_path = content_output.parent.parent / "escape.json"
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {manifest_path} and {len(levels)} normalized levels.")
    return 0


def audit(source: Path) -> int:
    paths = sorted(source.glob("trial_classic_*.tmx"), key=numeric_key)
    unknown: Counter[int] = Counter()
    for path in paths:
        tmx = load_tmx(path)
        unknown.update(
            gid
            for layer in tmx.layers.values()
            for gid in layer
            if gid not in CONNECTIONS and gid not in {0, 5}
        )
    if unknown:
        print(f"Unknown gids: {dict(sorted(unknown.items()))}")
        return 1
    print(f"Legacy TMX audit passed for {len(paths)} maps.")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--source",
        type=Path,
        default=Path("xTmx/modes/escape/prod"),
    )
    parser.add_argument(
        "--source-output",
        type=Path,
        default=Path("CampaignSource/escape"),
    )
    parser.add_argument(
        "--content-output",
        type=Path,
        default=Path("Content/campaign/maps/escape"),
    )
    parser.add_argument("--audit-only", action="store_true")
    args = parser.parse_args()
    if args.audit_only:
        return audit(args.source)
    return generate(args.source, args.source_output, args.content_output)


if __name__ == "__main__":
    raise SystemExit(main())
