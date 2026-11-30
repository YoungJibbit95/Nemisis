"""Check authored match starts against the cooked map. --cook also writes server descriptors."""

import argparse
import heapq
import json
import math

from validate_lore_maps import EPS, GRID, RADIUS, ROOT, STEP, WalkingGrid, read_map


EYE = 1.65
MAPS = ("helion", "nysa")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def eye(feet):
    x, y, z = feet
    return (x, y + EYE, z)


def occupy(grid, feet):
    x, y, z = feet
    require(all(math.isfinite(v) for v in feet), f"non-finite point {feet}")
    require(all(abs(v / GRID - round(v / GRID)) < EPS for v in (x, z)),
            f"off-grid X/Z at {feet}")
    node = grid.point(x, round(y, 4), z)
    require(node is not None, f"unsupported or obstructed standing point {feet}")
    return node


def crosses_box(start, end, box):
    lower, upper = 0.0, 1.0
    for a, b, center, half in zip(start, end, (box.x, box.y, box.z), (box.dx, box.dy, box.dz)):
        delta = b - a
        if abs(delta) < EPS:
            if abs(a - center) > half:
                return False
            continue
        first, last = sorted(((center - half - a) / delta, (center + half - a) / delta))
        lower, upper = max(lower, first), min(upper, last)
        if lower > upper:
            return False
    return True


def walk_distance(grid, start, end, closed_exit=None):
    """Shortest horizontal eight-neighbour walk. Diagonals require both side passages open."""
    source, target = occupy(grid, start), occupy(grid, end)
    tx, tz = divmod(target[0], grid.nz)
    closed = None
    if closed_exit is not None:
        closed = divmod(occupy(grid, closed_exit)[0], grid.nz)
    length = {source: 0.0}
    queue = [(0.0, 0.0, source)]
    while queue:
        _, cost, node = heapq.heappop(queue)
        if node == target:
            return cost
        if cost > length[node]:
            continue
        i, y = node
        ix, iz = divmod(i, grid.nz)
        for dx, dz in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (-1, 1), (1, -1), (-1, -1)):
            nx, nz = ix + dx, iz + dz
            if not (0 <= nx < grid.nx and 0 <= nz < grid.nz):
                continue
            if closed is not None and max(abs(nx - closed[0]), abs(nz - closed[1])) * GRID <= 2.5:
                continue
            j = nx * grid.nz + nz
            for h in grid.columns[j]:
                if abs(h - y) > STEP + EPS:
                    continue
                if dx and dz:
                    sides = (grid.columns[ix * grid.nz + nz], grid.columns[nx * grid.nz + iz])
                    if not all(any(max(abs(ys - y), abs(ys - h)) <= STEP + EPS for ys in side)
                               for side in sides):
                        continue
                next_cost = cost + GRID * (math.sqrt(2) if dx and dz else 1.0)
                other = (j, h)
                if next_cost + 1e-9 < length.get(other, math.inf):
                    length[other] = next_cost
                    ax, az = abs(nx - tx), abs(nz - tz)
                    estimate = GRID * (max(ax, az) + (math.sqrt(2) - 1) * min(ax, az))
                    heapq.heappush(queue, (next_cost + estimate, next_cost, other))
    raise ValueError(f"no standing route {start} -> {end}")


def read_lights(path):
    lights = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        fields = line.split()
        if fields and fields[0] == "light":
            x, y, z, radius, red, green, blue, intensity = map(float, fields[1:])
            lights[(x, y, z)] = (radius, red, green, blue, intensity)
    return lights


def validate(slug):
    data = json.loads((ROOT / f"configs/maps/duel/{slug}.json").read_text(encoding="utf-8-sig"))
    require(data["map"] == slug, "wrong map ID")
    path = ROOT / f"assets/maps/prototypes/{slug}.map"
    boxes, _, width, depth, _ = read_map(path)
    grid = WalkingGrid(boxes, width, depth)
    teams = data["spawns"]
    require([t["team"] for t in teams] == [0, 1], "expected teams 0 and 1")
    flanks = {p["id"]: p for p in data["flanks"]}
    require(len(flanks) == len(data["flanks"]) == 2, "expected two distinct flanks")
    rosters = [[team["feet"], team["wing_feet"], *team.get("squad_feet", [])] for team in teams]
    capacity = 6 if slug == "helion" else 2
    require(all(len(roster) == capacity for roster in rosters), "incomplete team spawn roster")
    lines = ["mode duel 1", f"mode tdm {capacity}"]
    approaches = {name: [] for name in flanks}
    print(f"{slug}: {width * 2:g} x {depth * 2:g} m")
    for team, roster in zip(teams, rosters):
        leader, wing = team["feet"], team["wing_feet"]
        require(math.dist(leader, wing) >= 1.5, "teammates too close")
        require(walk_distance(grid, leader, wing) < 6, "teammates separated by obstacle")
        exits = team["exits"]
        require(len(exits) == 2 and {e["flank"] for e in exits} == flanks.keys(), "invalid exit pair")
        for slot, feet in enumerate(roster):
            yaw = team["wing_yaw_degrees"] if slot == 1 else team["yaw_degrees"]
            require(all(math.dist(feet, other) >= 1.5 for other in roster[:slot]), "teammates too close")
            occupy(grid, feet)
            require(any(abs(b.top - feet[1]) <= EPS and abs(b.x - feet[0]) <= b.dx
                        and abs(b.z - feet[2]) <= b.dz for b in boxes.values()),
                    f"spawn centre lacks floor support: {feet}")
            require(math.isfinite(yaw) and -180 <= yaw <= 180, f"invalid yaw {yaw}")
            lines.append("spawn " + " ".join(f"{v:g}" for v in (team["team"], slot, *feet, yaw)))
        for index, route in enumerate(exits):
            gate = route["feet"]
            goal = flanks[route["flank"]]["feet"]
            after = walk_distance(grid, gate, goal)
            distances = tuple(walk_distance(grid, feet, gate, closed_exit=exits[1 - index]["feet"]) + after
                              for feet in roster)
            approaches[route["flank"]].append(distances)
            lengths = " / ".join(f"{distance:.2f}" for distance in distances)
            print(f"  team {team['team']} via {route['id']} -> {route['flank']}: {lengths} m")

    for flank, (a, b) in approaches.items():
        gap = max(abs(left - right) for left, right in zip(a, b))
        print(f"  {flank} | maximum side difference {gap:.2f} m")
        require(gap <= 1.5, f"{flank}: approach distance differs by more than 1.5 m")

    # Check both directions from eye to the opposite eye, and to the sides of the upper body.
    for start_team, target_team in (rosters, rosters[::-1]):
        for start in start_team:
            for target in target_team:
                dx, dz = target[0] - start[0], target[2] - start[2]
                span = math.hypot(dx, dz)
                require(span > 2 * RADIUS, "overlapping opposing teams")
                for side in (-RADIUS, 0, RADIUS):
                    offset = (target[0] - side * dz / span, eye(target)[1], target[2] + side * dx / span)
                    require(any(crosses_box(eye(start), offset, box) for box in boxes.values()),
                            f"enemy start visible {start} -> {offset}")
    require(len(data["sightlines"]) >= 2, "missing sightlines")
    for view in data["sightlines"]:
        a, b = view["from"], view["to"]
        for x, y, z in (a, b):
            occupy(grid, (x, y - EYE, z))
        require(math.dist(a, b) > 0 and not any(crosses_box(a, b, box) for box in boxes.values()),
                f"blocked or empty sightline: {view['label']}")
        print(f"  sightline {view['label']}: {math.dist(a, b):.2f} m")
    lights = read_lights(path)
    palettes = set()
    for cue in data["light_cues"]:
        occupy(grid, cue["feet"])
        source, sample = tuple(cue["light_position"]), eye(cue["feet"])
        require(source in lights, f"unknown light {source}")
        radius, red, _, blue, intensity = lights[source]
        nearest = sorted(lights, key=lambda pos: math.dist(pos, sample))[:8]
        require(intensity > 0 and source in nearest and math.dist(source, sample) < radius,
                f"cue out of effective light selection/range: {cue['label']}")
        require(not any(crosses_box(source, sample, box) for box in boxes.values()),
                f"fixture behind solid: {cue['label']}")
        if red != blue:
            palettes.add("warm" if red > blue else "cool")
    require(palettes == {"warm", "cool"}, "route cues must include warm and cool light")
    print(f"  {capacity ** 2} opposing pairs shielded | {len(data['light_cues'])} light cues")
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("maps", nargs="*", metavar="MAP")
    parser.add_argument("--cook", action="store_true", help="write verified .match files")
    args = parser.parse_args()
    for slug in args.maps or MAPS:
        if slug not in MAPS:
            parser.error(f"unknown duel map: {slug}")
        descriptor = validate(slug)
        target = ROOT / f"assets/maps/multiplayer/{slug}.match"
        if args.cook:
            target.parent.mkdir(parents=True, exist_ok=True)
            temporary = target.with_suffix(".match.tmp")
            temporary.write_text(descriptor, encoding="ascii", newline="\n")
            temporary.replace(target)
        else:
            require(target.is_file() and target.read_text(encoding="ascii") == descriptor,
                    f"stale match descriptor: {target.name}, rerun with --cook")


if __name__ == "__main__":
    main()
