import sys,os; sys.path.insert(0,"tools/map")
import numpy as np, chart, build as B, chart_read as R
from pyproj import Transformer
from shapely.geometry import Polygon
from shapely.ops import transform
from rasterio.features import rasterize
from rasterio.transform import from_origin
from scipy import ndimage as nd
os.environ["WW2_KERNELS"]="/home/bryan/ww2-data/asia/work/kernels.so"
chart.use("asia"); f=Transformer.from_crs(4326,B.PROJ,always_xy=True)
M="/home/bryan/ww2-data/asia/set/asia.map"
for n,ring in (("Tungting",[(112.0,29.55),(112.35,29.62),(112.75,29.60),(113.15,29.50),(113.15,29.25),(112.95,28.95),(112.9,28.75),(112.6,28.70),(112.35,28.75),(112.15,28.80),(111.95,28.95),(111.85,29.15),(111.9,29.4)]),
 ("Poyang",[(115.75,29.75),(116.2,29.8),(116.35,29.6),(116.75,29.35),(117.0,29.1),(116.9,28.75),(116.6,28.5),(116.3,28.45),(116.0,28.55),(115.85,28.85),(115.95,29.1),(116.0,29.35)])):
    g=transform(f.transform,Polygon(ring)); b=g.bounds
    x,y,c,h,cv=R.piece(M,8,*b)
    m=rasterize([(g,1)],h.shape,transform=from_origin(x,y+h.shape[0]*c,c,c))[::-1]>0
    k=c*c/1e6; hs=nd.uniform_filter(h,5)
    print(n,"ring",round(m.sum()*k),"km2; water now",round((m&(cv==0)).sum()*k),"median height of the water",np.median(h[m&(cv==0)]).round(1), "marsh",round((m&(cv==8)).sum()*k))
    print("  below level:",{L:round((m&((hs<L)|(cv==0))).sum()*k) for L in (12,14,15,16,17,18,20,24,25,26,27,28,29,30,31,32)})
