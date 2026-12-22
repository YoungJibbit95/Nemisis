"""Round the illustrative Iris optic hood without changing its inner opening."""

import math
from itertools import pairwise

from iris_finish_geometry import polish


def refine_hood(positions, normals, triangles):
    # This disconnected decorative island has 96 corners/96 triangles in the
    # hash-checked source. Its inner aperture remains the original geometry.
    hood = set(range(152, 248))
    opening = {i for i in hood if abs(positions[i][2]) < 0.014}
    interior = [face for face in triangles if all(i in opening for i in face)]
    body = [face for face in triangles if not any(i in hood for i in face)]
    if len(triangles) - len(body) != 96 or len(interior) != 40:
        raise ValueError("The source Iris hood topology changed")
    new_positions, new_normals, new_triangles, stats = polish(positions, normals, body)
    new_triangles.extend(interior)
    for i in opening:
        new_normals[i] = normals[i]

    def vertex(position, normal):
        index = len(new_positions)
        new_positions.append(position)
        new_normals.append(normal)
        return index

    sections = sorted({positions[i][0] for i in hood})
    if len(sections) != 6:
        raise ValueError("The source Iris end-bevel profile changed")
    segments = 5
    radius = 0.0044
    bevels = (-90.0, -45.0, 0.0, 0.0, 45.0, 90.0)
    outside = []
    for x, bevel in zip(sections, bevels):
        corner_points = [positions[i] for i in hood - opening if positions[i][0] == x]
        lo_y, hi_y = min(p[1] for p in corner_points), max(p[1] for p in corner_points)
        lo_z, hi_z = min(p[2] for p in corner_points), max(p[2] for p in corner_points)
        wall_normal = math.cos(math.radians(bevel))
        end_normal = math.sin(math.radians(bevel))
        ring = []
        for quadrant, (cy, cz) in enumerate(
            (
                (hi_y - radius, hi_z - radius),
                (lo_y + radius, hi_z - radius),
                (lo_y + radius, lo_z + radius),
                (hi_y - radius, lo_z + radius),
            )
        ):
            for step in range(segments + 1):
                angle = (quadrant + step / segments) * math.pi / 2
                dy, dz = math.cos(angle), math.sin(angle)
                y, z = (
                    max(lo_y, min(hi_y, cy + radius * dy)),
                    max(lo_z, min(hi_z, cz + radius * dz)),
                )
                ring.append(
                    vertex((x, y, z), (end_normal, wall_normal * dy, wall_normal * dz))
                )
        outside.append(ring)

    def quads(low, high, keep_winding=True):
        for i in range(len(low)):
            j = (i + 1) % len(low)
            for face in ((low[i], low[j], high[j]), (low[i], high[j], high[i])):
                if len(set(face)) == 3:
                    new_triangles.append(face if keep_winding else face[::-1])

    for low, high in pairwise(outside):
        quads(low, high)

    for section, sign in ((0, -1), (-1, 1)):
        x = sections[section]
        endpoints = [p for i, p in enumerate(positions) if i in opening and p[0] == x]
        lo_y, hi_y = min(p[1] for p in endpoints), max(p[1] for p in endpoints)
        lo_z, hi_z = min(p[2] for p in endpoints), max(p[2] for p in endpoints)
        inside = []
        for y, z in ((hi_y, hi_z), (lo_y, hi_z), (lo_y, lo_z), (hi_y, lo_z)):
            inside.extend([vertex((x, y, z), (float(sign), 0.0, 0.0))] * (segments + 1))
        quads(inside, outside[section], keep_winding=sign == -1)

    stats["rounded_hood_corners"] = 4
    stats["hood_arc_segments"] = segments
    return new_positions, new_normals, new_triangles, stats
