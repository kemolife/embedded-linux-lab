#!/bin/sh
# Boot the built Linux in QEMU. Login: root. Stop: type poweroff (or Ctrl+A, then X).
cd "$(dirname "$0")/images" && exec ./start-qemu.sh --use-system-qemu --serial-only "$@"
