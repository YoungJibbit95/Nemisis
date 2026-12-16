"""Bounded subdivision and normal finishing for the three static Iris props."""

from collections import defaultdict
from math import acos, hypot

MIN_CURVE = 0.000012


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def difference(a, b):
    return tuple(x - y for x, y in zip(a, b))


def cross(a, b):
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def unit(v):
    length = hypot(*v)
    return tuple(x / length for x in v) if length > 1e-14 else (0.0, 0.0, 0.0)


def bounds(positions):
    axes = tuple(zip(*positions))
    return tuple(map(min, axes)), tuple(map(max, axes))


def soften_normals(positions, normals, triangles, welded):
    # Corner-angle weights keep the diagonal of a quad from biasing its
    # outline. Preserve each authored split by selecting its own normal lobe.
    incident = defaultdict(list)
    for tri in triangles:
        a, b, c = [positions[i] for i in tri]
        face = unit(cross(difference(b, a), difference(c, a)))
        if face == (0.0, 0.0, 0.0):
            continue
        for i, j, k in (tri, tri[1:] + tri[:1], tri[2:] + tri[:2]):
            u = unit(difference(positions[j], positions[i]))
            v = unit(difference(positions[k], positions[i]))
            weight = acos(max(-1.0, min(1.0, dot(u, v))))
            incident[welded[i]].append((face, weight))

    smoothed = []
    for key, current in zip(welded, normals):
        aligned = [
            (face, weight)
            for face, weight in incident[key]
            if dot(face, current) >= 0.86
        ]
        average = unit(
            tuple(sum(face[c] * weight for face, weight in aligned) for c in range(3))
        )
        smoothed.append(
            unit(tuple(0.35 * a + 0.65 * b for a, b in zip(current, average)))
        )
    return smoothed


def curved_midpoints(positions, normals, triangles, welded):
    uses = defaultdict(list)
    for tri in triangles:
        for i, j, k in (tri, tri[1:] + tri[:1], tri[2:] + tri[:2]):
            a, b = welded[i], welded[j]
            uses[tuple(sorted((a, b)))].append((i, j, k) if a < b else (j, i, k))

    lo, hi = bounds(positions)
    rounded = {}
    for edge, sides in uses.items():
        # Preserve open boundaries, hard creases, and overlapping geometry.
        if len(sides) != 2 or edge[0] == edge[1]:
            continue
        (i, j, f), (p, q, g) = sides
        if min(dot(normals[i], normals[p]), dot(normals[j], normals[q])) < 0.992:
            continue
        u = unit(tuple(a + b for a, b in zip(normals[i], normals[p])))
        v = unit(tuple(a + b for a, b in zip(normals[j], normals[q])))
        a, b = positions[i], positions[j]
        direction = difference(b, a)
        length = hypot(*direction)
        if length < 1e-7 or dot(u, v) < 0.42:
            continue
        # A cubic edge with its endpoint tangents in the shading planes.
        linear = tuple((x + y) * 0.5 for x, y in zip(a, b))
        wu, wv = dot(direction, u), dot(direction, v)
        offset = tuple((wv * y - wu * x) * 0.125 for x, y in zip(u, v))
        shift = hypot(*offset)
        if shift < MIN_CURVE:
            continue
        altitude = min(
            hypot(*cross(direction, difference(positions[k], a))) / length
            for k in (f, g)
        )
        limit = min(0.00028, 0.18 * altitude, 0.14 * length)
        moved = tuple(
            max(low, min(high, x + d * min(1.0, limit / shift)))
            for x, d, low, high in zip(linear, offset, lo, hi)
        )
        displacement = hypot(*difference(moved, linear))
        if displacement >= MIN_CURVE:
            rounded[edge] = moved, displacement
    return rounded


def split_triangle(triangle, midpoints):
    if not any(midpoints):
        return [triangle]
    if all(midpoints):
        a, b, c = triangle
        x, y, z = midpoints
        return [(a, x, z), (x, b, y), (z, y, c), (x, y, z)]
    # Rotate first to a split edge, then ensure the opposite edge is whole.
    for index in range(3):
        if midpoints[index] and not midpoints[(index + 1) % 3]:
            a, b, c = triangle[index:] + triangle[:index]
            x, _, z = midpoints[index:] + midpoints[:index]
            if z:
                return [(a, x, z), (x, b, c), (x, c, z)]
            return [(a, x, c), (x, b, c)]
    raise ValueError("Invalid triangle split")


def polish(positions, normals, triangles):
    """Keep authored vertices/extrema and only split coherently curved edges."""
    welded = [tuple(round(c, 7) for c in p) for p in positions]
    shaded = soften_normals(positions, normals, triangles, welded)
    rounded = curved_midpoints(positions, shaded, triangles, welded)
    new_positions = positions.copy()
    new_normals = shaded.copy()
    split_indices = {}
    result = []
    for triangle in triangles:
        mids = []
        for a, b in zip(triangle, triangle[1:] + triangle[:1]):
            edge = tuple(sorted((welded[a], welded[b])))
            midpoint = None
            if edge in rounded:
                # Attribute splits keep their normals while sharing position.
                pair = tuple(sorted((a, b)))
                if pair not in split_indices:
                    split_indices[pair] = len(new_positions)
                    new_positions.append(rounded[edge][0])
                    new_normals.append(
                        unit(tuple(x + y for x, y in zip(shaded[a], shaded[b])))
                    )
                midpoint = split_indices[pair]
            mids.append(midpoint)
        split = split_triangle(triangle, tuple(mids))
        if len(split) > 1:
            a, b, c = [positions[i] for i in triangle]
            direction = cross(difference(b, a), difference(c, a))
            for face in split:
                a, b, c = [new_positions[i] for i in face]
                if dot(cross(difference(b, a), difference(c, a)), direction) <= 0.0:
                    raise ValueError("Rounded Iris edge inverted a source triangle")
        result.extend(split)
    metrics = {
        "curved_edges": len(rounded),
        "softened_vertices": sum(
            dot(unit(a), b) < 0.99999 for a, b in zip(normals, shaded)
        ),
        "max_curve_mm": round(
            1000 * max((entry[1] for entry in rounded.values()), default=0.0), 6
        ),
    }
    return new_positions, new_normals, result, metrics
