#!/usr/bin/env python3
"""The weather over Europe, day by day, 1939 to 1945: weather.py --src SRC --out europe.sky
Over a further chart (chart.py), from 1937 on: weather.py --src SRC --chart asia --more FOLDER --out asia.sky      FOLDER: the files of the years SRC/weather has not

From the Twentieth Century Reanalysis, version 3 (NOAA, CIRES and DOE; Slivinski et al. 2019), a work of the United States
government and in the public domain: daily means on a grid of 1 degree, worked out from the air pressure measured then.
Here averaged over squares of 256 km on the map. fetch.py weather gets the files (2.3 GB).

Layout: "WW2SKY1\\0", u32 side, u32 days, u32 first day (YYYYMMDD), u32 size, then zstd bytes:
  field by field, day by day, row 0 south, a byte each:
  mean and least temperature (2 x degrees C + 120); rain and snow as water (25 x root of mm a day); low cloud, per cent;
  wind to the east and north at 10 m (3 x m/s + 128); snow lying, cm; water in the top 10 cm of soil (400 x share of volume)"""
import argparse, datetime, struct
import numpy as np, zstandard
from osgeo import gdal
import build
gdal.UseExceptions()
SIDE = 32
YEARS = range(1939, 1946)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--chart")
    p.add_argument("--more", default="")
    a = p.parse_args()
    years = YEARS
    if a.chart:
        import chart
        chart.use(a.chart)
        years = range(1937, 1946)
    box = (build.X0, build.Y0, build.X0 + build.ROOT, build.Y0 + build.ROOT)

    def field(name, band=1):
        """All days of one quantity on the map's squares."""
        out = []
        for y in years:
            f = f'NETCDF:"{a.src + "/weather" if y in YEARS else a.more}/{name}.{y}.nc":{name.split(".")[0]}'
            ds = gdal.Open(f)
            n = 366 if y % 4 == 0 else 365
            layers = ds.RasterCount // n                        # soil comes in four layers; the first is the top
            scale, offset, none = ds.GetRasterBand(1).GetScale() or 1, ds.GetRasterBand(1).GetOffset() or 0, ds.GetRasterBand(1).GetNoDataValue()
            v = ds.ReadAsArray()[band - 1 if layers == 1 else 0::layers][:n].astype(np.float32)
            v = np.where(v == none, np.nan, v * scale + offset)
            gt = ds.GetGeoTransform()
            # Sample points inside each square, longitude 0..360 in the source.
            t = (np.arange(SIDE * 4) + 0.5) / 4 * build.ROOT / SIDE
            from pyproj import Transformer
            lon, lat = Transformer.from_crs(build.PROJ, 4326, always_xy=True).transform(*np.meshgrid(build.X0 + t, build.Y0 + t))
            lon, lat = np.nan_to_num(lon, posinf=0, neginf=0), np.nan_to_num(lat, posinf=0, neginf=0)
            i = np.clip(((lon % 360 - gt[0]) / gt[1]).astype(int), 0, v.shape[2] - 1)
            j = np.clip(((lat - gt[3]) / gt[5]).astype(int), 0, v.shape[1] - 1)
            q = v[:, j, i].reshape(n, SIDE, 4, SIDE, 4)
            import warnings
            with warnings.catch_warnings():
                warnings.simplefilter("ignore")
                q = np.nanmean(q, axis=(2, 4))
            out.append(np.nan_to_num(q))
        return np.concatenate(out)
    temp, low = field("air.2m") - 273.15, field("tmin.2m") - 273.15
    rain, cloud = field("apcp"), field("tcdc.lowcld")
    u, v = field("uwnd.10m"), field("vwnd.10m")
    snow, soil = field("snod"), field("soilw")
    days = temp.shape[0]
    at = lambda lon, lat: [int((k - o) / build.ROOT * SIDE) for k, o in zip(__import__("pyproj").Transformer.from_crs(4326, build.PROJ, always_xy=True).transform(lon, lat), (build.X0, build.Y0))]
    x, y = [int(k) for k in ((-77e3 - build.X0) / build.ROOT * SIDE, (-110e3 - build.Y0) / build.ROOT * SIDE)]        # Mokra
    print("raw ranges:", {n: (round(float(k.min()), 3), round(float(k.max()), 3)) for n, k in dict(temp=temp, low=low, rain=rain, cloud=cloud, u=u, snow=snow, soil=soil).items()})
    if rain[:365, y, x].sum() < 300:                            # the files hold means of three-hour sums
        rain = rain * 8
    rain = rain * (0.95 if a.chart else 0.65)                                          # the model rains too much: 1,125 mm at Mokra where some 700 are usual. Our correction. In Asia it is about right: 0.95 brings Shanghai, Peiping, Canton, Manila, Tokyo and Mukden to within a tenth; Burma and Szechwan stay too wet, Singapore and Calcutta too dry.
    if a.chart:
        for n, lon, lat, usual in (("Shanghai", 121.5, 31.2, 1150), ("Peiping", 116.4, 39.9, 620), ("Canton", 113.3, 23.1, 1650), ("Rangoon", 96.2, 16.9, 2600), ("Imphal", 93.9, 24.8, 1450), ("Singapore", 103.8, 1.4, 2400),
                                  ("Manila", 121.0, 14.6, 2050), ("Tokyo", 139.7, 35.7, 1550), ("Mukden", 123.4, 41.8, 690), ("Batavia", 106.8, -6.2, 1800), ("Chungking", 106.5, 29.6, 1100), ("Calcutta", 88.4, 22.6, 1600)):
            i, j = at(lon, lat)
            m = [rain[(k := np.array([(datetime.date(1937, 1, 1) + datetime.timedelta(int(d))).month == q for d in range(days)])), j, i].sum() / len(years) for q in range(1, 13)]
            print(f"  {n:10} {sum(m):5.0f} mm a year (usual {usual}); by month", *(f"{v:.0f}" for v in m), f"; January {temp[:31, j, i].mean():.0f} C, July {temp[181:212, j, i].mean():.0f} C")
    else:
        print("Mokra 1939: rain %.0f mm in the year, %.0f mm in September, %.0f in October; mean %.1f C, January 1940 %.1f C, snow then %.0f cm"
              % (rain[:365, y, x].sum(), rain[243:273, y, x].sum(), rain[273:304, y, x].sum(), temp[:365, y, x].mean(), temp[365:396, y, x].mean(), snow[365:396, y, x].mean() * 100))
    b = lambda k: np.clip(np.rint(k), 0, 255).astype(np.uint8)
    raw = b"".join(k.tobytes() for k in (b(temp * 2 + 120), b(low * 2 + 120), b(np.sqrt(np.maximum(rain, 0)) * 25), b(cloud), b(u * 3 + 128), b(v * 3 + 128), b(snow * 100), b(soil * 400)))
    z = zstandard.compress(raw, 19)
    with open(a.out, "wb") as f:
        f.write(struct.pack("<8sIIII", b"WW2SKY1\0", SIDE, days, years[0] * 10000 + 101, len(z)) + z)
    print(a.out, days, "days,", len(z), "bytes")


if __name__ == "__main__":
    main()
