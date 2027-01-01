#!/bin/sh
# Runs inside the container. /work is a Docker volume, /src is this folder.
set -e
[ -d /work/buildroot-2026.11 ] || tar -C /work -xf /src/dl/buildroot-2026.11.tar.xz
cd /work/buildroot-2026.11
make qemu_aarch64_virt_defconfig
# QEMU runs on the Mac, so do not build a second QEMU here
sed -i '/BR2_PACKAGE_HOST_QEMU/d' .config
cat /src/packages.config >> .config
make olddefconfig
make
mkdir -p /src/images
cp output/images/Image output/images/rootfs.ext4 output/images/start-qemu.sh /src/images/ 2>/dev/null || cp output/images/Image output/images/rootfs.ext? /src/images/
echo BUILD-OK

gcc -o /src/mqtt-proto/subscriber /src/mqtt-proto/subscriber.c -lmosquitto -lprotobuf-c
debugfs -d /work/buildroot-2026.11/output/images/rootfs.ext4 -w -R 'rm /usr/bin/subscriber' 2>/dev/null || true
debugfs -d /work/buildroot-2026.11/output/images/rootfs.ext4 -w -R 'write /src/mqtt-proto/subscriber /usr/bin/subscriber'
