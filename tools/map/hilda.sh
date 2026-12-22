#!/bin/bash
# Cut the two years we need out of HILDA+ (7.9 GB): hilda.sh SRC/history. In the container. Leaves hilda1939.tif and hilda2019.tif.
set -e
cd "$1"
python3 -c "import zipfile; z = zipfile.ZipFile('hilda.zip'); z.extract(next(n for n in z.namelist() if n.endswith('f_states.nc')), 'hilda')"
f=NETCDF:$(find hilda -name '*f_states.nc'):LULC_states
for y in 1939 2019; do gdal_translate -q -b $((y - 1898)) -projwin -26 73 61 33 -a_srs EPSG:4326 -a_nodata 99 -co COMPRESS=DEFLATE "$f" hilda$y.tif; done
rm -r hilda
echo "hilda.zip can go"
