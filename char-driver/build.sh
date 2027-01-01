#!/bin/sh
# Build mychar.ko against our kernel and put it into the image.
# Stop QEMU first: the image must not change while Linux is using it.
set -e
cd "$(dirname "$0")/.."
export DOCKER_HOST="unix://$HOME/.orbstack/run/docker.sock"
if pgrep -q qemu-system-aarch64; then echo "Stop QEMU first (poweroff)."; exit 1; fi
docker run --rm -v br-work:/work -v "$PWD":/src br-build sh -ec '
  O=/work/buildroot-2026.11/output
  make -C $O/build/linux-6.18.7 M=/src/char-driver ARCH=arm64 \
       CROSS_COMPILE=$O/host/bin/aarch64-buildroot-linux-gnu- modules
  debugfs -w -R "rm /root/mychar.ko" /src/images/rootfs.ext4 >/dev/null 2>&1
  debugfs -w -R "write /src/char-driver/mychar.ko /root/mychar.ko" /src/images/rootfs.ext4
'
