"""Tailor the Project first-person jacket around its actual armature in bind space."""

from math import dist, exp, sqrt

from cook_project_fps_candidate import values


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def unit(v):
    length = sqrt(dot(v, v))
    return tuple(x / length for x in v)


def bind_origin(inv):
    # glTF stores inverse binds column-major. Solve A p = -translation
    # directly in mesh space, including the Project rig's non-uniform scale.
    a, b, c = inv[:3], inv[4:7], inv[8:11]
    t = tuple(-x for x in inv[12:15])
    det = dot(a, cross(b, c))
    return tuple(dot(t, v) / det for v in (cross(b, c), cross(c, a), cross(a, b)))


def smoothstep(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3 - 2 * t)


def fit_sleeves(doc, binary, attributes):
    skin = doc["skins"][0]
    inverse_binds = values(doc, binary, skin["inverseBindMatrices"])
    by_name = {
        doc["nodes"][n]["name"]: m for n, m in zip(skin["joints"], inverse_binds)
    }
    arms = []
    for side in ("L", "R"):
        elbow, wrist = (
            bind_origin(by_name[name + "." + side])
            for name in ("DEF-forearm", "DEF-hand")
        )
        length = dist(elbow, wrist)
        axis = tuple((w - e) / length for w, e in zip(wrist, elbow))
        arms.append((elbow, length, axis))

    def fit(point, arm):
        elbow, length, axis = arm
        offset = tuple(p - e for p, e in zip(point, elbow))
        along = dot(offset, axis)
        t = along / length
        weight = smoothstep((t + 0.24) / 0.42) * smoothstep((1.06 - t) / 0.22)
        if weight == 0:
            return point
        radial = tuple(o - along * a for o, a in zip(offset, axis))
        radius = sqrt(dot(radial, radial))
        # The original heavy jacket has a 17 cm diameter halfway down the
        # arm. Retain the loose elbow and knitted wrist while taking in the
        # outer cloth above the gauntlet. Small folds survive the soft cap.
        inner = 0.046 - 0.017 * max(0.0, min(1.0, t))
        if radius <= inner:
            return point
        extra = radius - inner
        allowance = 0.030 - 0.006 * max(0.0, min(1.0, t))
        fitted = inner + allowance * (1.0 - exp(-extra / allowance))
        shrink = weight * (1.0 - fitted / radius)
        return tuple(p - shrink * r for p, r in zip(point, radial))

    result_positions, result_normals = [], []
    original_positions = values(doc, binary, attributes["POSITION"])
    original_normals = values(doc, binary, attributes["NORMAL"])
    for position, normal in zip(original_positions, original_normals):
        arm = min(arms, key=lambda a: dist(position, a[0]))
        fitted = fit(position, arm)
        result_positions.append(fitted)
        if fitted == position:
            result_normals.append(normal)
            continue
        # Transport the tangent plane through the cut so normal-map seams,
        # flat folds and UV duplicates retain their authored shading split.
        tangent = unit(cross(normal, (1, 0, 0) if abs(normal[0]) < 0.8 else (0, 1, 0)))
        bitangent = cross(normal, tangent)

        def transported(v):
            positive = fit(tuple(p + 0.00008 * x for p, x in zip(position, v)), arm)
            negative = fit(tuple(p - 0.00008 * x for p, x in zip(position, v)), arm)
            return tuple(a - b for a, b in zip(positive, negative))

        result_normals.append(unit(cross(transported(tangent), transported(bitangent))))
    return result_positions, result_normals
