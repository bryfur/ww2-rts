# On top of ww2-dev: compilers for machines we do not have here, and what runs their programs. tools/ports/run --image
#   clang with libc++    as on a Mac, as far as that can be had without one
#   aarch64 with qemu    Apple's processor, for the sums of the war
#   llvm-mingw with wine Windows: clang and libc++ again, and the C library that knows UTF-8 (ucrt), for which Ubuntu has no gcc
FROM ww2-dev
USER root
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      clang lld libc++-dev libc++abi-dev g++-aarch64-linux-gnu qemu-user wine64 wine xz-utils \
 && rm -rf /var/lib/apt/lists/*
RUN V=20261215 && curl -sSfL -o /tmp/m.tar.xz https://github.com/mstorsjo/llvm-mingw/releases/download/$V/llvm-mingw-$V-ucrt-ubuntu-22.04-x86_64.tar.xz \
 && echo "7f4e94c4c3a22644d55d161c15c3c0cb4aae2373a83af87e460bb8c0af7058be  /tmp/m.tar.xz" | sha256sum -c \
 && mkdir /opt/mingw && tar xJf /tmp/m.tar.xz -C /opt/mingw --strip-components=1 && rm /tmp/m.tar.xz
USER bryan
