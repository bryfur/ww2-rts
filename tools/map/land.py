#!/usr/bin/env python3
"""How the country looks, region by region: land.py --src SRC --vec europe.vec --out europe.land

Layout: "WW2LAND1", u32 side, u32 size, zstd bytes of two layers, a byte for each 2 km square, row 0 south:
  look     style of building | way the fields are laid out << 3 | what divides them << 5   (names in src/map/world.hpp)
  conifer  share of needle-leaved trees in the woods, 0-255

Conifers: HILDA+ 1.0 forest classes (Winkler et al. 2020, CC BY 4.0). Everything else is a rough division of our own, by
country and degree, after what is generally known of farmhouses, open fields, hedgerow country and dry walls."""
import argparse, struct
import numpy as np, zstandard
from osgeo import gdal
from scipy import ndimage as nd
from pyproj import Transformer
import build
gdal.UseExceptions()
SIDE = 4096
GERMAN, FRENCH, POLISH, SOUTH, NORTH, BRITISH, ALPINE, RUSSIAN = range(8)
STRIPS, OPEN, SMALL, HUGE = range(4)
NOTHING, HEDGES, WALLS = range(3)


def read_vec(path):
    """Country names by id, and the owner of each kilometre."""
    b = open(path, "rb").read()
    at = 8

    def u(f):
        nonlocal at
        v = struct.unpack_from("<" + f, b, at)
        at += struct.calcsize("<" + f)
        return v

    def s():
        nonlocal at
        n, = u("H")
        at += n
        return b[at - n:at].decode()
    names = {}
    for _ in range(u("I")[0]):
        c = u("BBBBfff")
        names[c[0]] = s()
    for _ in range(u("I")[0]):
        u("ffIBBB"), s()
    for _ in range(u("I")[0]):
        k, r, n = u("BBI")
        at += 8 * n
    side, z = u("II")
    return names, np.frombuffer(zstandard.decompress(b[at:at + z]), np.uint8).reshape(side, side)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True)
    p.add_argument("--vec", required=True)
    p.add_argument("--out", required=True)
    a = p.parse_args()
    names, owner = read_vec(a.vec)
    step = build.ROOT / SIDE
    xs, ys = build.X0 + (np.arange(SIDE) + 0.5) * step, build.Y0 + (np.arange(SIDE) + 0.5) * step
    k = np.arange(0, SIDE + 16, 16)
    lon, lat = Transformer.from_crs(build.PROJ, 4326, always_xy=True).transform(*np.meshgrid(build.X0 + (k + 0.5) * step, build.Y0 + (k + 0.5) * step))
    at = np.arange(SIDE) / 16
    lon, lat = (nd.map_coordinates(np.nan_to_num(v, posinf=0, neginf=0), np.meshgrid(at, at, indexing="ij"), order=1) for v in (lon, lat))
    # Owner per 2 km; the sea takes the nearest land's, so coasts and islands are not left out.
    own = owner[1::2, 1::2].copy()
    own = own[tuple(nd.distance_transform_edt((own == 0) | (own == 255), return_distances=False, return_indices=True))]
    of = lambda *n: np.isin(own, [i for i, v in names.items() if v in n])
    box = lambda w, s, e, n: (lon > w) & (lon < e) & (lat > s) & (lat < n)
    style = np.full((SIDE, SIDE), GERMAN, np.uint8)
    fields = np.full((SIDE, SIDE), OPEN, np.uint8)
    edges = np.zeros((SIDE, SIDE), np.uint8)
    west = of("Germany", "Danzig", "Denmark", "Netherlands")
    style[of("France", "Belgium", "Luxembourg", "Monaco", "Jersey", "Guernsey") & (lat > 44.8)] = FRENCH
    style[of("Poland", "Lithuania", "Latvia", "Estonia", "Slovakia", "Hungary", "Romania", "Bulgaria") | (of("Yugoslavia") & (lon > 17.5))] = POLISH
    style[of("Spain", "Portugal", "Italy", "Greece", "Turkey", "Albania", "Andorra", "San Marino", "Vatican City", "Libya", "Tunisia", "French Morocco", "Cyprus", "Malta", "Gibraltar",
             "Dodecanese", "Syria", "Lebanon", "Palestine", "Iraq", "Iran", "Tangier", "Egypt", "Transjordan") | (of("France") & (lat <= 44.8)) | (of("Yugoslavia") & (lon <= 17.5) & (lat < 44.6))] = SOUTH
    style[of("Sweden", "Norway", "Finland", "Iceland")] = NORTH
    style[of("United Kingdom", "Ireland", "Isle of Man")] = BRITISH
    style[of("Soviet Union") & (lat > 41)] = RUSSIAN
    style[of("Soviet Union") & (lat <= 43.4) & (lon > 40)] = SOUTH                      # the Caucasus
    # Alpine houses by height: the ground's mean over 2 km.
    h = build.warp(build.sources(a.src, "dem90", 1, (5, 43.5, 17, 48.5)), (build.X0, build.Y0, build.X0 + build.ROOT, build.Y0 + build.ROOT), SIDE, "average", gdal.GDT_Float32, -9999)
    style[box(5.2, 43.8, 16.2, 48.2) & (h > 750)] = ALPINE
    # Fields.
    fields[of("Poland", "Slovakia", "Hungary", "Romania", "Yugoslavia", "Bulgaria", "Albania", "Lithuania")] = STRIPS
    fields[of("Germany") & ((box(6, 47, 10.3, 51)) | box(15.5, 49.5, 19.2, 51.0))] = STRIPS    # split holdings of the south-west and Upper Silesia
    fields[of("Soviet Union")] = HUGE                                                          # collective farms since 1930
    small = (of("France") & ((lon < 0.2) & (lat > 46.2) & (lat < 49.9) & ~box(-0.9, 48.6, 0.2, 49.15) | box(0.2, 48.6, 1.0, 49.4) | box(1.0, 45.0, 3.6, 46.6) | box(3.6, 46.2, 4.6, 47.4))) \
        | of("United Kingdom", "Ireland", "Isle of Man", "Jersey", "Guernsey") | (of("Denmark", "Germany") & box(8, 53.9, 10.9, 57.8)) | (of("Spain", "Portugal") & (lon < -6.8) & (lat > 41.3)) \
        | (of("Spain") & (lat > 42.9)) | of("Norway", "Switzerland", "Sweden", "Finland", "Estonia", "Latvia") | (of("Netherlands", "Germany") & box(6.2, 51.6, 8.6, 53.0)) | (of("Belgium") & (lat > 50.3))
    fields[small] = SMALL
    hedged = (of("France") & small) | of("United Kingdom", "Ireland", "Isle of Man", "Jersey", "Guernsey") | (of("Denmark", "Germany") & box(8, 53.9, 10.9, 57.8)) | (of("Belgium") & (lat > 50.3)) \
        | (of("Netherlands", "Germany") & box(6.2, 51.6, 8.6, 53.0)) | (of("Spain") & (lat > 42.9))
    edges[hedged] = HEDGES
    walls = (of("United Kingdom") & (box(-4.2, 53.9, -1.6, 55.6) | (lat > 55.6) | box(-5, 52.6, -3.4, 53.5) | box(-2.0, 53.0, -1.5, 53.9))) | (of("Ireland") & (lon < -8.3)) | (of("Spain", "Portugal") & (lon < -5.5) & (lat < 42.9)) \
        | (of("Italy") & (lat < 41.2)) | of("Greece", "Malta", "Cyprus") | (of("Yugoslavia") & (style == SOUTH)) | (of("Norway") & (lon < 7.5)) | (of("Sweden") & (lat < 58.2)) | (of("France") & box(2.2, 44.2, 4.3, 45.2))
    edges[walls] = WALLS
    fields[walls & ~of("Sweden", "Norway", "United Kingdom", "Ireland")] = SMALL
    # Conifers: pure and half of mixed forest within some 12 km, else what grows at that latitude.
    v = gdal.Open(a.src + "/history/hilda1939.tif")
    raw = gdal.Warp("", v, format="MEM", dstSRS=build.WKT, outputBounds=(build.X0, build.Y0, build.X0 + build.ROOT, build.Y0 + build.ROOT), width=SIDE, height=SIDE, resampleAlg="near", dstNodata=99).ReadAsArray()[::-1]
    needle = np.where(np.isin(raw, (41, 43)), 1.0, np.where(raw == 45, 0.55, np.where(raw == 40, 0.4, 0.0))).astype(np.float32)
    wood = (raw // 10 == 4).astype(np.float32)
    s, w = nd.uniform_filter(needle, 13), nd.uniform_filter(wood, 13)
    usual = np.clip((lat - 48) / 14, 0.05, 0.9)
    share = (s + 0.03 * usual) / (w + 0.03)
    look = style | fields << 3 | edges << 5
    raw = look.astype(np.uint8).tobytes() + np.clip(share * 255, 0, 255).astype(np.uint8).tobytes()
    z = zstandard.compress(raw, 12)
    with open(a.out, "wb") as f:
        f.write(struct.pack("<8sII", b"WW2LAND1", SIDE, len(z)) + z)
    print(a.out, len(z), "bytes; conifers at Mokra, Normandy, Black Forest, Finland:",
          [round(float(share[int((y - build.Y0) / step), int((x - build.X0) / step)]), 2) for x, y in (Transformer.from_crs(4326, build.PROJ, always_xy=True).transform(lo, la) for lo, la in ((18.9, 50.97), (-0.6, 49.1), (8.2, 48.3), (27, 63)))])


if __name__ == "__main__":
    main()
