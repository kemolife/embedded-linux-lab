#!/bin/sh
# Cross-compile in the Buildroot container and put the program into the image.
# Stop QEMU first: the image must not change while Linux is using it.
set -e
cd "$(dirname "$0")/.."
export DOCKER_HOST="unix://$HOME/.orbstack/run/docker.sock"
if pgrep -q qemu-system-aarch64; then echo "Stop QEMU first (poweroff)."; exit 1; fi
docker run --rm -v br-work:/work -v "$PWD":/src br-build sh -ec '
  H=/work/buildroot-2026.11/output/host
  cd /src/mqtt-proto
  PATH=$H/bin:$PATH protoc --c_out=. sensor.proto
  for p in publisher subscriber; do
    $H/bin/aarch64-buildroot-linux-gnu-gcc -Wall -Wextra -O2 -o $p $p.c sensor.pb-c.c -lmosquitto -lprotobuf-c
    file $p
    debugfs -w -R "rm /root/$p" /src/images/rootfs.ext4 >/dev/null 2>&1
    debugfs -w -R "write $p /root/$p" /src/images/rootfs.ext4
    debugfs -w -R "set_inode_field /root/$p mode 0100755" /src/images/rootfs.ext4
  done
'
