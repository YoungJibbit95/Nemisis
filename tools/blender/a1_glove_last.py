"""Fit a field glove over the project's own anatomically modelled hand surface.

The normalized Project body provides the webbing, thumb saddle and palmar
creases. No body textures or source armature are copied into the field kit.
"""

import json
from pathlib import Path
import struct

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree


SOURCE = (
    Path(__file__).resolve().parents[2]
    / "assets/processed/normalized/project_assets/chr_project_male1.glb"
)
NAMES = {
    "index": "f_index",
    "middle": "f_middle",
    "ring": "f_ring",
    "little": "f_pinky",
    "thumb": "thumb",
}


class ProjectHand:
    def __init__(self):
        with SOURCE.open("rb") as stream:
            stream.seek(12)
            length, _ = struct.unpack("<II", stream.read(8))
            self.glb = json.loads(stream.read(length))
            stream.read(8)
            self.buffer = stream.read()
        skin = self.glb["skins"][0]
        self.joints = [self.glb["nodes"][n]["name"] for n in skin["joints"]]
        self.origin = np.linalg.inv(
            self.read(skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1)
        )[:, :3, 3]
        primitives = self.glb["meshes"][0]["primitives"]
        self.body = next(
            p
            for p in primitives
            if self.glb["materials"][p["material"]]["name"] == "Body"
        )
        self.positions = self.attr("POSITION")
        self.normals = self.attr("NORMAL")
        self.joint_ids = self.attr("JOINTS_0")
        self.weights = self.attr("WEIGHTS_0").astype(float)
        self.weights /= self.weights.sum(axis=1, keepdims=True)
        self.indices = self.read(self.body["indices"]).reshape(-1, 3)

    def read(self, index):
        a = self.glb["accessors"][index]
        v = self.glb["bufferViews"][a["bufferView"]]
        dtype = np.dtype(
            {5121: "u1", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]]
        )
        n = {"SCALAR": 1, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
        return np.ndarray(
            (a["count"], n),
            dtype=dtype,
            buffer=self.buffer,
            offset=v.get("byteOffset", 0) + a.get("byteOffset", 0),
            strides=(v.get("byteStride", dtype.itemsize * n), dtype.itemsize),
        )

    def attr(self, name):
        return self.read(self.body["attributes"][name])

    def head(self, name):
        return Vector(self.origin[self.joints.index(name)])


def basis(forward, across):
    f = forward.normalized()
    a = (across - f * across.dot(f)).normalized()
    return Matrix((f, a, f.cross(a))).transposed()


def relax_last(source_points, shaped_points, triangles):
    """Retain local surface detail while distributing the shear at thumb and digit webs.

    Each local edge neighbourhood supplies its best rigid rotation. The positional
    anchor keeps the physical hand targets, while the original triangles supply
    the wrist creases, finger profiles and spacing through the web.
    """
    raw, inverse = np.unique(np.round(source_points, 6), axis=0, return_inverse=True)
    anchors = np.zeros_like(raw, dtype=float)
    np.add.at(anchors, inverse, np.asarray(shaped_points))
    anchors /= np.bincount(inverse)[:, None]
    tri = inverse[np.asarray(triangles)]
    edges = np.unique(
        np.sort(tri[:, [0, 1, 1, 2, 2, 0]].reshape(-1, 2), axis=1), axis=0
    )
    edges = edges[edges[:, 0] != edges[:, 1]]
    u, v = np.concatenate((edges, edges[:, ::-1])).T
    reference = (raw[v] - raw[u]).astype(float)
    counts = np.bincount(u, minlength=len(raw))
    x = anchors.copy()
    total = np.maximum(counts, 1)[:, None]
    for _ in range(16):
        covariance = np.zeros((len(raw), 3, 3))
        np.add.at(covariance, u, (x[v] - x[u])[:, :, None] * reference[:, None, :])
        left, _, right = np.linalg.svd(covariance)
        left[:, :, -1] *= np.where(np.linalg.det(left @ right) < 0, -1, 1)[:, None]
        rotations = left @ right
        desired = np.einsum(
            "eij,ej->ei", (rotations[u] + rotations[v]) * 0.5, reference
        )
        for _ in range(7):
            target = np.zeros_like(x)
            np.add.at(target, u, x[v] - desired)
            target = (target + 0.055 * total * anchors) / (total * 1.055)
            x = x * 0.24 + target * 0.76
    return [Vector(p) for p in x[inverse]]


def rig_last(rig, side, mats, source, paths):
    suffix = "." + side
    names = {
        d: ["DEF-" + n + f".{i:02}" + suffix for i in (1, 2, 3)]
        for d, n in NAMES.items()
    }
    src_wrist = source.head("DEF-hand" + suffix)
    dst_wrist = rig.data.bones["hand" + suffix].head_local.copy()
    src_heads = {d: source.head(s[0]) for d, s in names.items()}
    dst_heads = {d: paths[d][0] for d in names}

    def make_axes(wrist, heads):
        forward = (heads["index"] + heads["little"]) * 0.5 - wrist
        across = heads["index"] - heads["little"]
        return basis(forward, across), forward.length, across.length

    src_basis, src_length, src_width = make_axes(src_wrist, src_heads)
    dst_basis, dst_length, dst_width = make_axes(dst_wrist, dst_heads)
    turn = dst_basis @ src_basis.transposed()
    stretch = (
        dst_basis
        @ Matrix.Diagonal((dst_length / src_length, dst_width / src_width, 1.08))
        @ src_basis.transposed()
    )
    finger_joint = {}
    for digit, segments in names.items():
        orient = turn
        for j, name in enumerate(segments):
            joint = source.joints.index(name)
            bind = source.head(name)
            target = rig.data.bones[f"{digit}.{j + 1:02}" + suffix]
            if j < 2:
                old = source.head(segments[j + 1]) - bind
            else:
                prev = source.head(segments[j - 1])
                axis = (bind - prev).normalized()
                # Recover the fingertip from the owned source shell; leaf bones have no child node.
                weighted = ((source.joint_ids == joint) * source.weights).sum(
                    axis=1
                ) > 0.55
                cloud = source.positions[weighted]
                projections = (cloud - np.array(bind)) @ np.array(axis)
                front = cloud[projections >= np.percentile(projections, 96)]
                old = Vector(np.mean(front, axis=0)) - bind
            new = target.tail_local - target.head_local
            # Transport roll through the flexed chain. Solving a nearly reversed
            # distal phalanx directly from the open bind can twist it around itself.
            orient = (orient @ old).rotation_difference(new).to_matrix() @ orient
            axis = old.normalized()
            elongation = new.length / old.length

            def fit_vertex(
                p,
                orient=orient,
                axis=axis,
                scale=elongation,
                start=bind.copy(),
                goal=target.head_local.copy(),
            ):
                v = p - start
                return goal + orient @ (
                    v * 1.06 + axis * ((scale - 1.06) * v.dot(axis))
                )

            finger_joint[joint] = (target.name, fit_vertex)

    def palm_vertex(p):
        v = p - src_wrist
        t = v.dot(src_basis.col[0]) / src_length
        # As the thumb web and knuckles fan out, locally follow the closest metacarpals.
        # The wrist itself stays pinned to the physical pivot.
        correction = Vector()
        total = 0.0
        for digit in names:
            distance = (src_heads[digit] - p).length
            w = 1 / (0.011 + distance) ** 3
            correction += (
                dst_heads[digit] - dst_wrist - stretch @ (src_heads[digit] - src_wrist)
            ) * w
            total += w
        return dst_wrist + stretch @ v + (correction / total) * min(1, max(0, t)) ** 1.5

    allowed = np.array(
        [
            n.endswith(suffix)
            and n.startswith(("DEF-hand.", "DEF-palm.", "DEF-thumb.", "DEF-f_"))
            for n in source.joints
        ]
    )
    palm_weight = (allowed[source.joint_ids] * source.weights).sum(axis=1)
    along = (source.positions - np.array(src_wrist)) @ np.array(src_basis.col[0])
    # Use one ring from the real wrist inside the new knitted cuff.
    proximity = np.linalg.norm(source.positions - np.array(src_wrist), axis=1)
    valid = ((palm_weight > 0.06) | (proximity < 0.064)) & (along > 0.010)
    faces = source.indices[np.all(valid[source.indices], axis=1)]
    used = np.unique(faces)
    points = []
    weights = []
    dorsal = []
    uvs = []
    index = {}
    src_up = src_basis.col[2] * (1 if side == "R" else -1)
    for vi in used:
        index[int(vi)] = len(points)
        raw = Vector(source.positions[vi])
        n = Vector(source.normals[vi]).normalized()
        p = raw + n * 0.00145
        x = Vector()
        influence = {}
        for ji, w in zip(source.joint_ids[vi], source.weights[vi]):
            if w < 0.00001:
                continue
            segment = finger_joint.get(ji)
            if segment:
                key, pose = segment
                x += pose(p) * w
            else:
                key = "hand" + suffix
                x += palm_vertex(p) * w
            influence[key] = influence.get(key, 0) + w
        # The body last has a long flared wrist. Grade its lower 26 mm into the
        # gauntlet's oval opening, following the real forearm direction below the pivot.
        run = (raw - src_wrist).dot(src_basis.col[0])
        if run < 0.026:
            fore = rig.data.bones["lower_arm" + suffix]
            axis = (fore.tail_local - fore.head_local).normalized()
            a = dst_basis.col[1] - axis * axis.dot(dst_basis.col[1])
            a.normalize()
            n_axis = axis.cross(a)
            if n_axis.dot(dst_basis.col[2]) < 0:
                n_axis.negate()
            local = src_basis.transposed() @ (raw - src_wrist)
            sx = max(-0.026, min(0.026, local.y * 0.82))
            sy = max(-0.021, min(0.021, local.z * 0.82))
            fitted = dst_wrist + axis * (run * 0.83) + a * sx + n_axis * sy
            t = min(1, max(0, (run + 0.005) / 0.031))
            x = fitted.lerp(x, t * t * (3 - 2 * t))
            # The underside of a wrist creases with the forearm. Share this short
            # transition with the matching cuff rings during pronation and flexion.
            fore_weight = 0.82 * (1 - t * t * (3 - 2 * t))
            own = influence.get("hand" + suffix, 0)
            influence["lower_arm" + suffix] = own * fore_weight
            influence["hand" + suffix] = own * (1 - fore_weight)
        points.append(x)
        weights.append(influence)
        dorsal.append(n.dot(src_up))
        coord = src_basis.transposed() @ (raw - src_wrist)
        uvs.append((coord.x / 0.045, coord.y / 0.045 + coord.z / 0.15))
    polys = [[index[int(v)] for v in f] for f in faces]
    points = relax_last(source.positions[used], points, polys)
    mesh = bpy.data.meshes.new("Field glove on Project hand last " + side)
    mesh.from_pydata(points, [], polys)
    obj = bpy.data.objects.new("chr_a1_fp_arms_01_lod0_glove_" + side.lower(), mesh)
    bpy.context.collection.objects.link(obj)
    obj.parent = rig
    mesh.materials.append(mats["leather"])
    uv = mesh.uv_layers.new(name="Glove grain")
    for p in mesh.polygons:
        p.use_smooth = True
        for li, vi in zip(p.loop_indices, p.vertices):
            uv.data[li].uv = uvs[vi]
    groups = {}
    for vi, group in enumerate(weights):
        for name, w in group.items():
            if name not in groups:
                groups[name] = obj.vertex_groups.new(name=name)
            groups[name].add([vi], w, "REPLACE")
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.000018)
    bm.verts.ensure_lookup_table()
    # Relax sharp shears at the embedded thumb metacarpal while retaining the
    # finger pads. The welded palm and the loops around each digital web remain continuous.
    thumb_joint = rig.data.bones["thumb.01" + suffix].head_local
    for _ in range(4):
        moves = []
        for v in bm.verts:
            d = (v.co - thumb_joint).length
            if d > 0.056 or len(v.link_edges) < 3:
                continue
            ring = [e.other_vert(v).co for e in v.link_edges]
            centroid = sum(ring, Vector()) / len(ring)
            strength = 0.35 * (1 - (d / 0.056) ** 2)
            moves.append((v, v.co.lerp(centroid, strength)))
        for v, co in moves:
            v.co = co
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    arm = obj.modifiers.new("Anatomical field rig", "ARMATURE")
    arm.object = rig
    return obj, (
        source.positions[used],
        points,
        polys,
        src_wrist,
        src_heads,
        src_basis,
        src_up,
    )


def sew_cuff(hand, sleeve, opening, rig, side, mats):
    """Weld the shoulder-to-wrist garment and hand last into one closed deforming shell."""
    import a1_field_gloves as fabric

    local = "." + side
    bm = bmesh.new()
    bm.from_mesh(hand.data)
    boundary = [e for e in bm.edges if e.is_boundary]
    start = boundary[0].verts[0]
    loop = [start]
    prior = None
    while True:
        v = loop[-1]
        near = [
            e.other_vert(v)
            for e in v.link_edges
            if e.is_boundary and e.other_vert(v) != prior
        ]
        candidate = near[0]
        if candidate == start:
            break
        prior = v
        loop.append(candidate)
    if len(loop) != len(boundary):
        raise ValueError("Hand surface must have a single wrist opening")
    # The donor wrist was cut along triangles. Cut the sewn edge on a common
    # cross-section, keeping its own perimeter and its complete skin weighting.
    wrist = rig.data.bones["hand" + local].head_local
    palm = (rig.data.bones["middle.01" + local].head_local - wrist).normalized()
    seam_depth = sum((v.co - wrist).dot(palm) for v in loop) / len(loop)
    for v in loop:
        v.co += palm * (seam_depth - (v.co - wrist).dot(palm))
    ring = [v.co.copy() for v in loop]
    groups = [
        {
            hand.vertex_groups[g.group].name: g.weight
            for g in hand.data.vertices[v.index].groups
            if g.weight > 0
        }
        for v in loop
    ]
    bm.to_mesh(hand.data)
    bm.free()
    hand.data.update()
    n, m = len(opening), len(ring)
    indices = min(
        (
            [((start + sign * j) % m) for j in range(m)]
            for start in range(m)
            for sign in (-1, 1)
        ),
        key=lambda ids: sum(
            (opening[i] - ring[ids[round(i * m / n) % m]]).length_squared
            for i in range(n)
        ),
    )
    ring = [ring[i] for i in indices]
    groups = [groups[i] for i in indices]
    surface = fabric.Surface()
    rings = []
    colours = []
    for row, t in enumerate(
        (0.0, 0.065, 0.13, 0.19, 0.235, 0.28, 0.34, 0.40, 0.48, 0.60, 0.73, 0.86, 1.0)
    ):
        if row == 12:
            coords = ring
        else:
            coords = []
            for i, a in enumerate(opening):
                j = i * m / n
                lo = int(j)
                high = (lo + 1) % m
                b = ring[lo].lerp(ring[high], j - lo)
                coords.append(a.lerp(b, t))
            center = sum(coords, Vector()) / n
            ridge = (
                0.0019 if row in (2, 4) else (0.0006 if row in (1, 3, 5) else 0.0002)
            )
            if row:
                coords = [p + (p - center).normalized() * ridge for p in coords]
        ids = []
        for i, p in enumerate(coords):
            if row == 12:
                w = groups[i]
            else:
                dst = groups[round(i * m / n) % m]
                w = {key: t * value for key, value in dst.items()}
                w["lower_arm" + local] = w.get("lower_arm" + local, 0) + 1 - t
            ids.extend(surface.loop([p], w))
        if rings:
            left = rings[-1]
            right = ids
            a = b = 0
            while a < len(left) or b < len(right):
                ta = (a + 1) / len(left)
                tb = (b + 1) / len(right)
                if abs(ta - tb) < 1e-8:
                    poly = (
                        left[a % len(left)],
                        left[(a + 1) % len(left)],
                        right[(b + 1) % len(right)],
                        right[b % len(right)],
                    )
                    a += 1
                    b += 1
                elif ta < tb:
                    poly = (
                        left[a % len(left)],
                        left[(a + 1) % len(left)],
                        right[b % len(right)],
                    )
                    a += 1
                else:
                    poly = (
                        left[a % len(left)],
                        right[(b + 1) % len(right)],
                        right[b % len(right)],
                    )
                    b += 1
                surface.faces.append(poly)
                surface.face_uv.append(
                    ((0, 0), (0.15, 0), (0.15, 0.12), (0, 0.12))[: len(poly)]
                )
                colours.append(1 if row == 4 else 0)
        rings.append(ids)
    cuff = surface.mesh("Field cuff " + side, rig, mats["rubber"])
    cuff.data.materials.append(mats["binding"])
    for p, col in zip(cuff.data.polygons, colours):
        p.material_index = col
    bpy.ops.object.select_all(action="DESELECT")
    for o in (hand, cuff, sleeve):
        o.select_set(True)
    bpy.context.view_layer.objects.active = hand
    bpy.ops.object.join()
    bm = bmesh.new()
    bm.from_mesh(hand.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.000019)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    # Folds and other embellishments may touch the sleeve, but the load-bearing
    # skin has no free edge where fingers, wrist, cuff and arm meet.
    if any(e.is_boundary for e in bm.edges):
        open_count = sum(e.is_boundary for e in bm.edges)
        raise ValueError(f"{side} joined glove has {open_count} unsewn boundary edges")
    bm.to_mesh(hand.data)
    bm.free()
    hand.data.update()


def dorsal_panel(fit, rig, side, mats):
    """Lay a stitched leather reinforcement on the fitted glove's curved back."""
    import a1_field_gloves as fabric

    s = "." + side
    raw, shaped, polys, wrist, heads, frame, up = fit
    palm = (heads["index"] + heads["little"]) * 0.5 - wrist
    axis = frame.col[1]
    tree = BVHTree.FromPolygons(raw, polys, all_triangles=True)
    outward = (
        rig.data.bones["middle.01" + s].head_local
        - rig.data.bones["hand" + s].head_local
    ).cross(
        rig.data.bones["index.01" + s].head_local
        - rig.data.bones["little.01" + s].head_local
    ).normalized() * (1 if side == "R" else -1)
    cloth = fabric.Surface()
    stitch = fabric.Surface()
    previous = None
    edges = [[], []]
    for row, (t, width) in enumerate(
        (
            (0.30, 0.009),
            (0.35, 0.015),
            (0.45, 0.019),
            (0.56, 0.022),
            (0.68, 0.025),
            (0.78, 0.026),
            (0.85, 0.023),
            (0.89, 0.012),
        )
    ):
        points = []
        for j in range(15):
            u = (j - 7) / 7
            goal = wrist + palm * t + axis * width * u
            p, n, face, _ = tree.ray_cast(goal + up * 0.09, -up, 0.16)
            if p is None:
                p, n, face, _ = tree.find_nearest(goal + up * 0.012)
            ia, ib, ic = polys[face]
            a, b, c = (Vector(raw[i]) for i in (ia, ib, ic))
            e, f = b - a, c - a
            coef = np.linalg.lstsq(np.array([e, f]).T, np.array(p - a), rcond=None)[0]
            a, b, c = (shaped[i] for i in (ia, ib, ic))
            p = a + (b - a) * coef[0] + (c - a) * coef[1]
            n = (b - a).cross(c - a).normalized()
            if n.dot(outward) < 0:
                n = -n
            lift = 0.0013 + 0.0013 * (1 - u * u)
            points.append(p + n * lift)
        ids = cloth.loop(points, {"hand" + s: 1})
        if previous:
            for j in range(14):
                face = (previous[j], previous[j + 1], ids[j + 1], ids[j])
                a, b, c = (cloth.points[k] for k in face[:3])
                if (b - a).cross(c - a).dot(outward) < 0:
                    face = tuple(reversed(face))
                cloth.faces.append(face)
                cloth.face_uv.append(
                    (
                        (j / 7, row / 4),
                        ((j + 1) / 7, row / 4),
                        ((j + 1) / 7, (row + 1) / 4),
                        (j / 7, (row + 1) / 4),
                    )
                )
        previous = ids
        for k, j in enumerate((1, 13)):
            edges[k].append(points[j] + outward * 0.0007)
    for edge in edges:
        for a, b in zip(edge, edge[1:]):
            for f in (0, 0.5):
                fabric.line(
                    stitch,
                    [a.lerp(b, f + 0.08), a.lerp(b, f + 0.37)],
                    0.00060,
                    "hand" + s,
                )
    cloth.mesh("chr_a1_fp_arms_01_lod0_dorsal_" + side.lower(), rig, mats["rubber"])
    stitch.mesh(
        "chr_a1_fp_arms_01_lod0_dorsal_seam_" + side.lower(), rig, mats["binding"]
    )
