#!/bin/sh
# Put the CAN-enabled kernel and rootfs into images/, then add our programs again.
# Stop QEMU first. The old rootfs is kept as images/rootfs.ext4.bak.
set -e
cd "$(dirname "$0")/.."
export DOCKER_HOST="unix://$HOME/.orbstack/run/docker.sock"
if pgrep -q qemu-system-aarch64; then echo "Stop QEMU first (poweroff)."; exit 1; fi
cp images/rootfs.ext4 images/rootfs.ext4.bak
docker run --rm -v br-work:/work -v "$PWD":/src br-build sh -ec '
  cd /work/buildroot-2026.11/output/images
  cp Image /src/images/Image
  cp -L rootfs.ext4 /src/images/rootfs.ext4'
./mqtt-proto/build.sh
./hello-module/build.sh
./char-driver/build.sh
./can/build.sh
echo INSTALL-OK
