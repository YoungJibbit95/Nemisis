"""Prepare small cutout vegetation for the existing botany silhouette cutter."""

import json


def plant_channels(source, recipe, contents, botany):
    # Keep diffuse RGB and opacity registered through geometry cutting. The
    # botany stage floods transparent texels and performs the final JPEG encode.
    cv2, np = botany.cv2, botany.np
    doc = json.loads(contents[source["geometry"]])
    (material,) = doc["materials"]
    alpha = source["alpha"][material["name"]]
    result = dict(contents)
    side = recipe["canopy_size"]
    for i, slot in enumerate([*botany.texture_slots(material), None]):
        uri = (
            alpha
            if slot is None
            else doc["images"][doc["textures"][slot["index"]]["source"]]["uri"]
        )
        image = cv2.imdecode(
            np.frombuffer(contents[uri], dtype="u1"), cv2.IMREAD_UNCHANGED
        )
        if image is None or image.shape[:2] != (2048, 2048):
            raise ValueError(f"Expected 2K square channel for {uri}")
        target = side // 2 if i == 2 else side
        resized = cv2.resize(image, (target, target), interpolation=cv2.INTER_AREA)
        if i == 1:
            vectors = resized.astype("f4") / 127.5 - 1
            vectors /= np.maximum(np.linalg.norm(vectors, axis=-1, keepdims=True), 1e-6)
            resized = np.rint((vectors + 1) * 127.5).clip(0, 255).astype("u1")
        if i in (0, 3):
            ok, data = cv2.imencode(".png", resized)
        else:
            ok, data = cv2.imencode(
                ".jpg",
                resized,
                [
                    cv2.IMWRITE_JPEG_QUALITY,
                    96,
                    cv2.IMWRITE_JPEG_SAMPLING_FACTOR,
                    cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444,
                ],
            )
        if not ok:
            raise ValueError(f"Failed to encode {uri}")
        result[uri] = data.tobytes()
    return result
