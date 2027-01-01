# embedded-linux-lab

Learning embedded Linux on a Mac (Apple Silicon): a Buildroot system in QEMU, MQTT with protobuf in C, a kernel module, a character driver, CAN on `vcan` and a CAN to MQTT gateway. No board is needed.

```text
can_temp --CAN--> gateway --protobuf over MQTT--> mosquitto --> subscriber
```

## Folders

| Path | What is there |
| --- | --- |
| `Dockerfile`, `build.sh`, `run.sh` | Buildroot build and QEMU start |
| `mqtt-proto/` | publisher, subscriber, `sensor.proto` |
| `hello-module/`, `char-driver/` | kernel code |
| `can/` | SocketCAN sender and receivers |
| `gateway/` | CAN to MQTT gateway |

## Setup

You need OrbStack (or Docker) and QEMU (`brew install qemu`). The scripts use the OrbStack socket `~/.orbstack/run/docker.sock`; change `DOCKER_HOST` in them for another Docker.

These steps were collected after the work was done. A build from an empty machine has **not** been tested.

```sh
git clone https://github.com/kemolife/embedded-linux-lab.git
cd embedded-linux-lab
mkdir -p dl
curl -L -o dl/buildroot-2026.11.tar.xz https://buildroot.org/downloads/buildroot-2026.11.tar.xz
docker build -t br-build .
docker volume create br-work
docker run --rm -v br-work:/work -v "$PWD":/src br-build sh /src/build.sh
./can/install.sh        # builds our programs and puts them into the image
./run.sh                # login: root, exit with: poweroff
```

Known problem: the last lines of `build.sh` (after `BUILD-OK`) compile the subscriber with the container's own compiler and are expected to fail. The images are already copied at that point.

`install.sh` does not build the gateway: run `./gateway/build.sh` with QEMU stopped.

## Gateway demo, inside QEMU

```sh
ip link add dev vcan0 type vcan && ip link set vcan0 up
/root/subscriber &
/root/gateway &
/root/can_temp > /dev/null &
```
