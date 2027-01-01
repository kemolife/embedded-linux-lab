#!/bin/sh
# Cross-compile gateway.c and put it into the image as /root/gateway.
# Stop QEMU first: the image must not change while Linux is using it.
set -e
cd "$(dirname "$0")/.."
export DOCKER_HOST="unix://$HOME/.orbstack/run/docker.sock"
if pgrep -q qemu-system-aarch64; then echo "Stop QEMU first (poweroff)."; exit 1; fi
docker run --rm -v br-work:/work -v "$PWD":/src br-build sh -ec '
  H=/work/buildroot-2026.11/output/host
  cd /src/mqtt-proto
  PATH=$H/bin:$PATH protoc --c_out=. sensor.proto
  $H/bin/aarch64-buildroot-linux-gnu-gcc -Wall -Wextra -O2 -I. -o /tmp/gateway \
      /src/gateway/gateway.c sensor.pb-c.c -lmosquitto -lprotobuf-c
  debugfs -w -R "rm /root/gateway" /src/images/rootfs.ext4 >/dev/null 2>&1
  debugfs -w -R "write /tmp/gateway /root/gateway" /src/images/rootfs.ext4
  debugfs -w -R "set_inode_field /root/gateway mode 0100755" /src/images/rootfs.ext4
'
