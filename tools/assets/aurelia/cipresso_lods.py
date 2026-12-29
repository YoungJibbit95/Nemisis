"""Preserve complete cypress sprays, forked boughs and root sections at the LOD cuts."""

from math import ceil, cos, radians, sin

import cv2
import numpy as np


def levels(v, triangles, importance, counts):
    # Draw preferred groups last. A pixel credited to a secondary group is
    # one the primary boughs could not cover. Use several azimuths and both
    # upward and downward projections to retain the sides and the underskirt.
    p = v[:, :3].astype(float)
    start = np.cumsum([0, *counts[:-1]])
    main = importance[start] == 2
    labels = np.repeat(np.arange(len(counts)), counts)
    order = np.argsort(importance, kind="stable")
    visible = np.zeros(len(counts), dtype=np.int64)
    peak = visible.copy()
    for pitch in (-25, 0, 25):
        a = radians(pitch)
        for yaw in range(0, 360, 30):
            b = radians(yaw)
            axes = np.array([[cos(b), 0, sin(b)], [sin(b)*sin(a), cos(a), -cos(b)*sin(a)]])
            plane = p @ axes.T
            scale = 660 / np.ptp(plane[:, 1])
            shape = (672, ceil(np.ptp(plane[:, 0])*scale) + 12)
            screen = np.zeros(shape, np.int32)
            pixels = np.rint((plane - plane.min(0))*scale + 5).astype("i4")
            for tri, label in zip(pixels[triangles[order]], labels[order], strict=True):
                cv2.fillConvexPoly(screen, tri, int(label) + 1)
            samples = np.bincount(screen.ravel(), minlength=len(counts)+1)[1:]
            visible += samples
            peak = np.maximum(peak, samples)
    # Whole strips only. Never detach flowers from their stems.
    score = (visible + 4*peak) / np.array(counts)
    score += .025 * importance[start]
    score[main] = np.inf
    rank = np.argsort(-score, kind="stable")
    total = np.cumsum(np.asarray(counts)[rank])
    if sum(np.asarray(counts)[main]) > 6976:
        raise ValueError("Primary cypress geometry over budget")
    result = np.zeros(len(counts), dtype=np.uint8)
    for i, budget in ((1, 7900), (2, 6976)):
        result[rank[total <= budget]] = i
    return np.repeat(result, counts)
