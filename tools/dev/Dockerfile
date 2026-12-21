# Build tools and map pipeline. The game itself runs on the host, which has the same Ubuntu release.
FROM ubuntu:26.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      build-essential cmake ninja-build git ca-certificates curl pkg-config ccache gdb \
      glslang-tools spirv-tools vulkan-validationlayers mesa-vulkan-drivers vulkan-tools \
      libwayland-dev wayland-protocols libxkbcommon-dev libdecor-0-dev libegl-dev \
      libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxtst-dev libxfixes-dev \
      libdbus-1-dev libudev-dev libasound2-dev libpulse-dev libpipewire-0.3-dev \
      libzstd-dev \
      python3 python3-numpy python3-scipy python3-rasterio python3-shapely python3-fiona python3-pyproj \
      python3-zstandard python3-pil python3-fonttools fonts-noto-core gdal-bin \
 && rm -rf /var/lib/apt/lists/*
# A virtual screen, to test the window, mouse and keyboard without a monitor (tools/dev/window-test).
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends xvfb xdotool imagemagick x11-utils \
 && rm -rf /var/lib/apt/lists/*
RUN userdel -r ubuntu 2>/dev/null; useradd -u 1000 -m bryan
USER bryan
