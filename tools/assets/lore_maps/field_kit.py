"""Reusable metre-authored natural landmarks with separate near and far meshes."""

from math import cos, pi, sin, tau
from random import Random

from cook_outer_facility_trim import axis, cross, minus
from geometry import Mesh
from natural_mesh import face, leaf, stone_face, tube
from surfaces import BARK, FRAME, FROND, GLASS, LEAF, PANEL, STONE, STRIP


PLACEMENTS = {
    "helion": ((-30, 0, -25), (26, 0, -26), (-28, 0, 8)),
    "kairon": ((34, 4, 15), (16, 4, -26)),
    "nysa": ((-45, 0, -4), (44, 0, -15), (43, 0, 23), (-59, 0, 39),
             (-71, 0, 1), (60, 0, 48)),
    "khepra": ((-55, 3, -38), (57, 3, -27), (47, 3, 42), (-37, 3, 44)),
    "boreas": ((-45, 0, -30), (44, 0, -30), (-44, 0, 24)),
}

# Width, height and depth of the bottom obstacle rather than the leaf canopy.
COLLIDERS = {
    "helion": (1.16, 0.46, 1.16),
    "kairon": (2.15, 1.25, 1.62),
    "nysa": (1.20, 1.55, 1.20),
    "khepra": (2.35, 1.08, 1.70),
    "boreas": (2.20, 1.36, 1.72),
}


def placements(slug):
    return PLACEMENTS.get(slug, ())


def bounds(slug):
    return COLLIDERS.get(slug, (0, 0, 0))


def fern(mesh, x, y, z, radius, rng, near):
    count = 8 if near else 5
    leaflets = 5 if near else 2
    phase = rng.uniform(0, tau)
    for i in range(count):
        heading = phase + tau * i / count
        scale = radius * rng.uniform(0.72, 1.12)
        spine = [(x, y, z)]
        for j in range(leaflets):
            t = (j + 1) / (leaflets + 1)
            center = (
                x + cos(heading) * scale * t,
                y + scale * (0.66 * t - 0.32 * t * t),
                z + sin(heading) * scale * t,
            )
            spine.append(center)
            for side in (-1, 1):
                leaf(
                    mesh,
                    FROND if j % 3 == 0 else LEAF,
                    center,
                    heading + side * 0.81,
                    scale * (0.46 - 0.28 * t),
                    0.13 - 0.25 * t,
                )
        tip = (
            x + cos(heading) * scale * 0.94,
            y + scale * 0.34,
            z + sin(heading) * scale * 0.94,
        )
        spine.append(tip)
        radii = [
            scale * (0.018 - 0.015 * j / (len(spine) - 1)) for j in range(len(spine))
        ]
        tube(mesh, spine, radii, 4 if near else 3)
        leaf(mesh, FROND, tip, heading, scale * 0.28, -0.10)


def nysa_leaf(mesh, origin, angle, length, width, tilt, variation, material, near):
    """A narrow folded blade with a curved tip and a few irregular edge notches."""
    dx, dz = cos(angle), sin(angle)
    segments = 4 if near else 2
    rings = []
    for i in range(segments + 1):
        t = i / segments
        bulge = sin(pi * t) ** 0.72
        notch = 0.82 if variation % 3 == 0 and i == segments // 2 else 1.0
        blade_width = width * bulge * notch
        # Longitudinal droop and transverse fold pick up different sky angles.
        center = (
            origin[0] + dx * length * t,
            origin[1] + length * (tilt * t + 0.12 * sin(pi * t) - 0.09 * t * t),
            origin[2] + dz * length * t,
        )
        edge_y = center[1] - blade_width * (0.24 + 0.08 * sin(variation))
        left = (center[0] - dz * blade_width, edge_y, center[2] + dx * blade_width)
        right = (center[0] + dz * blade_width, edge_y, center[2] - dx * blade_width)
        rings.append((left, center, right, t))
    for i, (a, b) in enumerate(zip(rings, rings[1:])):
        for side in (0, 1):
            p0, p1 = a[side], a[side + 1]
            q0, q1 = b[side], b[side + 1]
            u0, u1 = (0.02, 0.5) if side == 0 else (0.5, 0.98)
            if i:
                face(mesh, material, (q0, p1, p0),
                     ((u0, 1-b[3]), (u1, 1-a[3]), (u0, 1-a[3])))
            if i + 1 < segments:
                face(mesh, material, (q1, p1, q0),
                     ((u1, 1-b[3]), (u1, 1-a[3]), (u0, 1-b[3])))


def nysa_ground(mesh, near):
    """Sparse fallen leaves and three species of low shoots around the roots."""
    rng = Random("nysa-ground-v2")
    for i in range(30):
        angle = rng.uniform(0, tau)
        distance = rng.uniform(0.82, 2.30)
        x, z = distance * cos(angle), distance * sin(angle)
        phase = rng.uniform(0, tau)
        size = rng.uniform(0.18, 0.39)
        kind = i % 5
        # All silhouette-bearing clumps survive in both LODs.
        offsets = [rng.uniform(-0.16, 0.16) for _ in range(3)]
        for blade in range(3 if near else 2):
            heading = phase + blade * (tau / 3) + offsets[blade]
            plant_y = 0.03 + (0.012 if kind == 0 else 0)
            nysa_leaf(mesh, (x, plant_y, z), heading, size * (1.2 if kind < 2 else 0.8),
                      size * (0.09 if kind < 2 else 0.15),
                      0.72 if kind < 2 else 0.27, i + blade, FROND if kind == 2 else LEAF, near)
        if kind == 4:
            # The tucked brown leaf remains low enough for players to see targets over it.
            nysa_leaf(mesh, (x+0.10, 0.028, z-0.06), phase + 0.9, size * 0.9,
                      size * 0.16, -0.01, i, BARK, near)


def nysa_verges(mesh):
    """Low growth follows the damp boundary and the water court; leave the dry walk and doors clear."""
    rng = Random("nysa drainage banks")
    banks = [((-49, -14), (-47, 15)), ((-37, 37), (-21, 36)),
             ((46, -27), (46, -3)), ((41, 29), (28, 34)),
             ((-18, 29), (-7, 28)), ((5, 27.8), (17, 29.5)),
             ((-41, -5.5), (-33, -3)), ((-50, -6), (-47, -4))]
    for start, end in banks:
        for _ in range(12):
            t = rng.random()
            x = start[0] + (end[0]-start[0])*t + rng.uniform(-0.82, 0.82)
            z = start[1] + (end[1]-start[1])*t + rng.uniform(-0.70, 0.70)
            phase = rng.uniform(0, tau)
            for j in range(rng.randint(4, 8)):
                angle = phase + j*2.4 + rng.uniform(-0.28, 0.28)
                length = rng.uniform(0.22, 0.59)
                nysa_leaf(mesh, (x, 0.024, z), angle, length, length*rng.uniform(0.07, 0.18),
                          rng.uniform(0.24, 0.67), j, FROND if j % 3 == 0 else LEAF, False)


def nysa_tree(mesh, near):
    """One consistent seven-limb tree for both LODs; repeated models share all materials."""
    rng = Random("nysa-tree-v2")
    height, radius = 7.4, 3.15
    trunk = [(0, 0, 0), (-height*0.035, height*0.28, 0),
             (height*0.07, height*0.69, -height*0.025), (height*0.035, height*0.96, 0)]
    tube(mesh, trunk, [height*s for s in (0.13, 0.084, 0.040, 0.012)], 11 if near else 7)
    phase = rng.uniform(0, tau)
    for branch in range(7):
        local = Random(819 + branch)
        angle = phase + tau * branch / 7 + local.uniform(-0.19, 0.19)
        dx, dz = cos(angle), sin(angle)
        root_length = height * local.uniform(0.18, 0.27)
        root = (dx*root_length, 0.025, dz*root_length)
        flare = (dx*height*0.13, height*0.065, dz*height*0.13)
        tube(mesh, [(0, height*0.24, 0), flare, root],
             [height*0.045, height*0.028, 0.014], 5 if near else 3)
        start = (height*0.024, height*local.uniform(0.49, 0.69), 0)
        shoulder = (dx*radius*0.26, height*local.uniform(0.71, 0.82), dz*radius*0.26)
        crown = (dx*radius*local.uniform(0.62, 0.77), height*local.uniform(0.84, 0.98),
                 dz*radius*local.uniform(0.62, 0.77))
        tube(mesh, [start, shoulder, crown], [height*0.033, height*0.020, 0.019], 6 if near else 4)
        for twig in range(3):
            fraction = 0.40 + twig*0.29
            origin = tuple(a+(b-a)*fraction for a, b in zip(shoulder, crown))
            heading = angle + (-1 if twig % 2 == 0 else 1)*local.uniform(0.45, 0.82)
            reach = radius*local.uniform(0.28, 0.37)
            tip = (origin[0]+cos(heading)*reach, origin[1]+reach*0.18, origin[2]+sin(heading)*reach)
            tube(mesh, [origin, tip], [0.026, 0.006], 4 if near else 3)
            for j in range(18):
                f = (j+1)/18
                node = tuple(a+(b-a)*f for a, b in zip(origin, tip))
                leaf_angle = heading + (-1 if j % 2 else 1)*local.uniform(0.63, 1.13)
                size = reach*local.uniform(0.78, 1.08)
                width = size*local.uniform(0.15, 0.21)
                tilt = local.uniform(-0.29, 0.19)
                material = FROND if local.random() < 0.3 else LEAF
                nysa_leaf(mesh, node, leaf_angle, size, width, tilt, branch*24+twig*8+j, material, near)
    nysa_ground(mesh, near)
    # A second, slender specimen and a fern thicket give each shared forest
    # island three recognisable vertical scales while using one field draw.
    sapling = [(1.30, 0, -0.85), (1.18, 1.4, -0.80), (1.30, 2.7, -0.69),
               (1.63, 4.2, -0.57)]
    tube(mesh, sapling, [0.12, 0.09, 0.055, 0.01], 7 if near else 5)
    for branch in range(8 if near else 5):
        angle = branch * 2.4
        t = 0.35 + (branch % 4) * 0.15
        stem = (1.18 + t * 0.42, 1.4 + t * 2.8, -0.80 + t * 0.23)
        tip = (stem[0] + cos(angle) * 1.15, stem[1] + 0.38, stem[2] + sin(angle) * 1.15)
        tube(mesh, [stem, tip], [0.034, 0.008], 4 if near else 3)
        for j in range(5 if near else 3):
            f = (j + 1) / (6 if near else 4)
            node = tuple(a + (b-a)*f for a, b in zip(stem, tip))
            nysa_leaf(mesh, node, angle + (-0.8 if j % 2 else 0.8), 0.45, 0.075,
                      0.25, j + branch, FROND if j % 3 == 0 else LEAF, near)
    fern(mesh, -1.55, 0.02, 0.72, 0.85, rng, near)
    fern(mesh, -1.18, 0.02, 1.38, 0.54, rng, near)


def greeneries(mesh, slug, near):
    rng = Random(slug)
    if slug == "helion":
        profile = [(0, 0.28), (0.12, 0.40), (0.39, 0.55), (0.45, 0.58)]
        mesh.lathe(FRAME, 0, 0, 0, profile, 10 if near else 6)
        mesh.lathe(PANEL, 0, 0.45, 0, [(0, 0.49), (0.018, 0.47)], 10 if near else 6)
        fern(mesh, 0, 0.468, 0, 0.67, rng, near)
        return
    nysa_tree(mesh, near)


def vein(mesh, material, tri, spread):
    a, b, c = tri
    normal = axis(cross(minus(b, a), minus(c, a)))
    # Barycentric endpoints follow the fracture facet without z-fighting.
    uvw = ((0.57, 0.13, 0.30), (0.26, 0.36, 0.38), (0.11, 0.59, 0.30))
    points = [
        tuple(
            sum(p[i] * w for p, w in zip(tri, weights)) + normal[i] * 0.003
            for i in range(3)
        )
        for weights in uvw
    ]
    for p, q in zip(points, points[1:]):
        across = axis(cross(minus(q, p), normal))
        offset = tuple(a * spread for a in across)
        mesh.quad(
            material,
            tuple(a + d for a, d in zip(p, offset)),
            tuple(a + d for a, d in zip(q, offset)),
            tuple(a - d for a, d in zip(q, offset)),
            tuple(a - d for a, d in zip(p, offset)),
        )


def split_fracture(mesh, material, tri, near):
    if not near:
        stone_face(mesh, material, *tri)
        return (tri,)
    a, b, c = tri

    def sample(ab, ac):
        x, y, z = (p + ab * (q - p) + ac * (r - p) for p, q, r in zip(a, b, c))
        # A shared displacement field keeps adjacent microfacets joined.
        fold = 0.008 * sin(x * 48 + z * 31 + y * 53) + 0.010 * sin(
            z * 27 - x * 21 + y * 67
        )
        return x * (1 + fold), y, z * (1 + fold)

    faces = []
    n = 3
    for i in range(n):
        for j in range(n - i):
            a0, b0 = i / n, j / n
            a1, b1 = (i + 1) / n, (j + 1) / n
            faces.append((sample(a0, b0), sample(a1, b0), sample(a0, b1)))
            if i + j + 1 < n:
                faces.append((sample(a1, b0), sample(a1, b1), sample(a0, b1)))
    for triangle in faces:
        stone_face(mesh, material, *triangle)
    return faces


def mineral(mesh, slug, near):
    w, h, d = bounds(slug)
    side_count = 14 if near else 7
    phase = {"kairon": 0.3, "khepra": 1.1, "boreas": 0.8}[slug]
    profiles = {
        "kairon": (
            (0, 0.84),
            (0.22, 1),
            (0.43, 0.79),
            (0.68, 0.83),
            (0.86, 0.56),
            (1, 0.20),
        ),
        "khepra": (
            (0, 0.78),
            (0.16, 1),
            (0.31, 0.76),
            (0.56, 0.82),
            (0.81, 0.52),
            (1, 0.28),
        ),
        "boreas": (
            (0, 0.81),
            (0.16, 0.99),
            (0.38, 0.83),
            (0.64, 0.70),
            (0.86, 0.48),
            (1, 0.27),
        ),
    }
    profile = profiles[slug]
    if near:
        # A tight setback at selected strata gives chipped, raised fracture lips.
        profile = tuple(
            band
            for i, (height, radius) in enumerate(profile)
            for band in (
                ((height - 0.019, radius * 0.972), (height, radius))
                if i in (2, 3, 4)
                else ((height, radius),)
            )
        )
    else:
        profile = profile[:2] + profile[3::2]
    rings = []
    for height, scale in profile:
        ring = []
        for side in range(side_count):
            a = tau * side / side_count + phase
            irregular = 0.86 + 0.10 * sin(3 * a + phase) + 0.045 * cos(5 * a + height)
            x = (cos(a) * scale * irregular + 0.20 * height) * w * 0.5
            slip = 0.047 * sin(2 * a + phase) + 0.023 * cos(3 * a - 0.74)
            y = h * (height * (0.94 + 0.06 * sin(a + phase)) + slip * sin(pi * height))
            z = (sin(a) * scale * irregular - 0.10 * height) * d * 0.5
            ring.append((x, y, z))
        rings.append(ring)
    for layer, (lo, hi) in enumerate(zip(rings, rings[1:])):
        for j in range(side_count):
            k = (j + 1) % side_count
            angle = tau * j / side_count + phase
            exposure = cos(angle + 0.4) + 0.30 * sin(3 * angle + 0.5 * layer)
            material = STONE
            if slug == "khepra":
                if exposure > 0.63 and layer > (2 if near else 0):
                    material = GLASS if near and exposure > 1.12 else PANEL
                elif exposure > -0.62 or layer > (4 if near else 1):
                    material = PANEL
            if slug == "boreas" and near and 1 < layer < 5 and exposure > 1.05:
                material = GLASS
            tri = (lo[j], hi[j], hi[k])
            pieces = split_fracture(mesh, material, tri, near)
            split_fracture(mesh, material, (lo[j], hi[k], lo[k]), near)
            if near and layer in (2, 4, 6) and (j + 2 * layer) % 6 == 0:
                vein(
                    mesh,
                    STRIP if slug == "kairon" else GLASS,
                    pieces[3],
                    0.005 if slug == "kairon" else 0.004,
                )
    for ring, cap, top in (
        (rings[0], (0, 0, 0), False),
        (rings[-1], (w * 0.10, h, -d * 0.05), True),
    ):
        for j in range(side_count):
            k = (j + 1) % side_count
            indices = (j, k) if not top else (k, j)
            split_fracture(mesh, STONE, (cap, ring[indices[0]], ring[indices[1]]), near)


def build(slug, near):
    """Return an origin-at-ground model. Inactive maps return an empty mesh."""
    mesh = Mesh()
    if slug in ("helion", "nysa"):
        greeneries(mesh, slug, near)
    elif slug in ("kairon", "khepra", "boreas"):
        mineral(mesh, slug, near)
    return mesh
