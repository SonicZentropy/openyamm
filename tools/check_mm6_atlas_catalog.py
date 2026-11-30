#!/usr/bin/env python3
"""Load the MM6 Atlas catalog the way the engine does and summarise what the Atlas will show.

Uses the real shipped tables under assets_dev/engine/data_tables so the output reflects the
installed catalog, not a mock: map names come from map_stats.txt and the up/down/left/right
adjacency comes from outdoor_travels.txt.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ATLAS = ROOT / "assets_dev/engine/world/atlas/mm6.yml"
MAP_STATS = ROOT / "assets_dev/engine/data_tables/map_stats.txt"
TRAVELS = ROOT / "assets_dev/engine/data_tables/outdoor_travels.txt"
MAPS_DIR = ROOT / "assets_dev/worlds/mm6/maps"


def read_names() -> dict[str, str]:
    names = {}
    for line in MAP_STATS.read_text(encoding="utf-8", errors="replace").splitlines()[3:]:
        cells = line.split("\t")
        if len(cells) > 3:
            names[cells[2].strip()] = cells[1].strip()
    return names


def parse_catalog() -> list[dict]:
    rows = []
    for match in re.finditer(r"\{file:\s*([\w.\-]+)([^}]*)\}", ATLAS.read_text(encoding="utf-8")):
        body = match.group(2)
        row = {"file": match.group(1), "hidden": "hidden: true" in body}
        area = re.search(r"area:\s*(\d+)", body)
        pos = re.search(r"position:\s*\[([\d.]+),\s*([\d.]+)\]", body)
        parent = re.search(r"parent:\s*([\w.\-]+)", body)
        if area:
            row["area"] = int(area.group(1))
        if pos:
            row["position"] = (float(pos.group(1)), float(pos.group(2)))
        if parent:
            row["parent"] = parent.group(1)
        rows.append(row)
    return rows


def main() -> int:
    rows = parse_catalog()
    positioned = {row["file"]: row["position"] for row in rows if "position" in row}
    files = [row["file"] for row in rows]
    problems = []

    if len(files) != len(set(files)):
        problems.append("duplicate map rows")
    if len(positioned) != len(set(positioned.values())):
        problems.append("two regions share an anchor")
    for name, (u, v) in positioned.items():
        if not (0.0 <= u <= 1.0 and 0.0 <= v <= 1.0):
            problems.append(f"anchor out of range: {name}")

    for row in rows:
        parent = row.get("parent")
        if parent and parent not in files:
            problems.append(f"{row['file']}: unknown parent {parent}")

    edges = 0
    for line in TRAVELS.read_text(encoding="utf-8", errors="replace").splitlines()[1:]:
        cells = line.split("\t")
        if len(cells) < 4 or not cells[0].endswith(".odm") or cells[0] not in positioned:
            continue
        for direction, column in (("up", 1), ("down", 4), ("left", 7), ("right", 10)):
            if len(cells) <= column:
                continue
            destination = cells[column].strip()
            if not destination.endswith(".odm") or destination not in positioned:
                continue
            edges += 1
            (x1, y1), (x2, y2) = positioned[cells[0]], positioned[destination]
            ok = {"up": y2 < y1, "down": y2 > y1, "left": x2 < x1, "right": x2 > x1}[direction]
            if not ok:
                problems.append(f"{cells[0]} must be {direction} of {destination}")

    on_disk = {p.name for p in MAPS_DIR.iterdir() if p.suffix in (".blv", ".odm")}
    if on_disk - set(files):
        problems.append(f"maps on disk missing from the catalog: {sorted(on_disk - set(files))}")
    if set(files) - on_disk:
        problems.append(f"catalog lists maps that are not on disk: {sorted(set(files) - on_disk)}")

    names = read_names()
    print(f"catalog rows: {len(files)} ({len(positioned)} regions with anchors, "
          f"{sum(1 for r in rows if 'parent' in r)} linked indoors, {sum(1 for r in rows if r['hidden'])} hidden)")
    print(f"travel-table edges checked: {edges}")
    for name, (u, v) in sorted(positioned.items(), key=lambda item: item[1][1]):
        print(f"  {u:5.2f} {v:5.2f}  {name:12s} {names.get(name, '?')}")
    if problems:
        print("PROBLEMS:")
        for problem in problems:
            print("  -", problem)
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
