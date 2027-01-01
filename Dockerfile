FROM debian:bookworm
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential bc bison flex file cpio rsync unzip wget ca-certificates \
    python3 perl libncurses-dev libssl-dev libelf-dev xz-utils bzip2 patch git
RUN useradd -m builder && mkdir /work && chown builder /work
USER builder
WORKDIR /work
