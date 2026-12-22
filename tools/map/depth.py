#!/usr/bin/env python3
"""How deep the sea is: depth.py fetch SRC | depth.py --src SRC --out europe.depth

GEBCO_2020 grid, 15 arc-seconds (public domain; asked for: "GEBCO Compilation Group (2020) GEBCO 2020 Grid"), read in strips from NOAA's ERDDAP server.
The file: "WW2DEEP1", u32 side, u32 size, zstd bytes: a byte for each 1 km square of the map, row 0 south; 0 land, else how deep, by the scale
metres = value^2 / 16 (so 1 is 6 cm, 40 is 100 m, 255 is over 4,000 m). Harbours, fairways and rivers are not in it: World::depth adds them."""
import argparse, os, struct, sys, time, urllib.request

URL = "https://coastwatch.pfeg.noaa.gov/erddap/griddap/GEBCO_2020.nc?elevation[({a}):1:({b})][(-25):1:(60)]"


def fetch(src):
    os.makedirs(src + "/depth", exist_ok=True)
    for la in range(34, 72, 2):
        f = f"{src}/depth/gebco_{la}.nc"
        if os.path.exists(f):
            continue
        for k in range(5):
            try:
                r = urllib.request.Request(URL.format(a=la, b=la + 2), headers={"User-Agent": "map-build/1.0"})
                b = urllib.request.urlopen(r, timeout=300).read()
                open(f + ".part", "wb").write(b)
                os.replace(f + ".part", f)
                print(f, len(b), flush=True)
                break
            except Exception as e:
                print(la, e, flush=True)
                time.sleep(20 * 2 ** k)
        else:
            sys.exit("the server does not want to; try another day")
        time.sleep(4)


def main():
    if sys.argv[1] == "fetch":
        return fetch(sys.argv[2])
    import numpy as np, zstandard
    from osgeo import gdal
    import build
    gdal.UseExceptions()
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True), p.add_argument("--out", required=True)
    a = p.parse_args()
    files = [f"{a.src}/depth/gebco_{la}.nc" for la in range(34, 72, 2)]
    side = 8192
    # The deepest things matter less than the shoals: the mean over the square, of what is sea in it.
    kw = dict(format="MEM", srcSRS="EPSG:4326", srcNodata=32767, dstSRS=build.WKT, outputBounds=(build.X0, build.Y0, build.X0 + build.ROOT, build.Y0 + build.ROOT), width=side, height=side, dstNodata=32767, outputType=gdal.GDT_Float32)
    sea = []
    for f in files:
        d = gdal.Open(f)
        m = gdal.GetDriverByName("MEM").Create("", d.RasterXSize, d.RasterYSize, 1, gdal.GDT_Float32)
        e = d.ReadAsArray().astype(np.float32)
        e[e >= 0] = 32767
        m.SetGeoTransform(d.GetGeoTransform()), m.SetProjection("EPSG:4326"), m.GetRasterBand(1).SetNoDataValue(32767), m.GetRasterBand(1).WriteArray(e)
        sea.append(m)
    h = gdal.Warp("", sea, resampleAlg="average", **kw).ReadAsArray()[::-1]
    deep = np.where((h < 0) & (h > -12000), -h, 0)
    v = np.clip(np.ceil(np.sqrt(deep * 16)), 0, 255).astype(np.uint8)
    z = zstandard.compress(v.tobytes(), 19)
    with open(a.out, "wb") as f:
        f.write(struct.pack("<8sII", b"WW2DEEP1", side, len(z)) + z)
    print(a.out, len(z), "bytes; sea", int((v > 0).sum()), "km2")
    from pyproj import Transformer
    fwd = Transformer.from_crs(4326, build.PROJ, always_xy=True)
    for n, lo, la in (("Danzig Bay", 19.0, 54.6), ("off Gdynia", 18.62, 54.53), ("German Bight", 7.5, 54.3), ("Dover Strait", 1.5, 50.95), ("Norwegian Sea", 3, 66), ("Great Belt", 11.0, 55.3), ("Sognefjord", 6.0, 61.1), ("Black Sea", 34, 43)):
        x, y = fwd.transform(lo, la)
        print(f"  {n}: {int(v[int((y - build.Y0) / 1000), int((x - build.X0) / 1000)]) ** 2 / 16:.0f} m")


if __name__ == "__main__":
    main()
