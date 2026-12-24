"""A piece of a finished map file as arrays, for the tools that ask the land: heights in metres and the main class of cover, row 0 south, at the cells of one level."""
import ctypes, struct
import numpy as np
import build as B

KEEP = {}


def entries(path):
    if path not in KEEP:
        e = B.entries(path)
        KEEP[path] = {int(k): i for i, k in enumerate(e["key"])}, e
    return KEEP[path]


def piece(path, level, x0, y0, x1, y1):
    """(west, south, cell, heights, cover) of the whole tiles of `level` that hold the box of chart metres. Where nothing is stored: sea."""
    at, e = entries(path)
    side = B.ROOT / (1 << level)
    i0, i1, j0, j1 = int((x0 - B.X0) // side), int((x1 - B.X0) // side), int((y0 - B.Y0) // side), int((y1 - B.Y0) // side)
    n = B.CELLS
    h, c = np.zeros(((j1 - j0 + 1) * n, (i1 - i0 + 1) * n), np.float32), np.zeros(((j1 - j0 + 1) * n, (i1 - i0 + 1) * n), np.uint8)
    with open(path, "rb") as f:
        for j in range(j0, j1 + 1):
            for i in range(i0, i1 + 1):
                k = at.get(level << 48 | j << 24 | i)
                if k is None:
                    continue
                t = e[k]
                f.seek(int(t["offset"]))
                raw, N = f.read(int(t["hsize"]) + int(t["csize"])), int(t["n"])
                H, C = np.empty((n + 3, n + 3), np.uint16), np.empty((2, N, N), np.uint8)
                assert B.kernels().read_tile(raw, int(t["hsize"]), int(t["csize"]), B.ptr(H), B.ptr(C)) == 0
                q = np.s_[(j - j0) * n:(j - j0 + 1) * n, (i - i0) * n:(i - i0 + 1) * n]
                h[q] = (H[1:n + 1, 1:n + 1].astype(np.float32) + H[2:n + 2, 1:n + 1] + H[1:n + 1, 2:n + 2] + H[2:n + 2, 2:n + 2]) * 0.025 - 500
                s = (N - 2) // n
                c[q] = C[0, 1 + s // 2:N - 1:s, 1 + s // 2:N - 1:s] & 15
    return B.X0 + i0 * side, B.Y0 + j0 * side, side / n, h, c
