# Builds the pCloud console client from this tree on CachyOS.
#
#   podman build --build-arg CACHYOS_IMAGE=docker.io/cachyos/cachyos-v4:latest \
#     --memory=4g --cpu-quota=200000 --force-rm --tag localhost/pcloudcc .
#
# The image then holds the client at /src/console-client/pCloudCC/pcloudcc and its
# library at /src/console-client/pCloudCC/libpcloudcc_lib.so. Both link FUSE 2.
ARG CACHYOS_IMAGE=docker.io/cachyos/cachyos:latest
FROM ${CACHYOS_IMAGE}

RUN pacman --disable-sandbox --sync --refresh --sysupgrade --noconfirm --needed \
    base-devel cmake boost boost-libs fuse2 openssl systemd-libs pkgconf

COPY . /src/console-client/
WORKDIR /src/console-client/pCloudCC

RUN set -eux; \
    cd lib/pclsync; \
    make clean; \
    make fs; \
    cd ../mbedtls; \
    cmake .; \
    make clean; \
    make; \
    cd ../..; \
    cmake .; \
    make
