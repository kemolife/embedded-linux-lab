#!/bin/sh
# Cross-compile can_send and can_recv and put them into the image.
# Stop QEMU first: the image must not change while Linux is using it.
set -e
cd "$(dirname "$0")/.."
export DOCKER_HOST="unix://$HOME/.orbstack/run/docker.sock"
if pgrep -q qemu-system-aarch64; then echo "Stop QEMU first (poweroff)."; exit 1; fi
docker run --rm -v br-work:/work -v "$PWD":/src br-build sh -ec '
  H=/work/buildroot-2026.11/output/host
  for p in can_send can_recv can_temp can_temp_recv; do
    $H/bin/aarch64-buildroot-linux-gnu-gcc -Wall -Wextra -o /tmp/$p /src/can/$p.c
    debugfs -w -R "rm /root/$p" /src/images/rootfs.ext4 >/dev/null 2>&1
    debugfs -w -R "write /tmp/$p /root/$p" /src/images/rootfs.ext4
    debugfs -w -R "set_inode_field /root/$p mode 0100755" /src/images/rootfs.ext4
  done
'
