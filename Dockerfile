# Vice Loader (Vice Custom Mod) — PS5 FW 14.42 Toolchain Container
# Installs Clang/LLD + latest ps5-payload-dev/sdk (with PS5 FW 14.40/14.42 kernel offsets).
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    curl \
    git \
    make \
    clang \
    lld \
    llvm \
    python3 \
    socat \
    && rm -rf /var/lib/apt/lists/*

# Build and install latest ps5-payload-sdk from master (includes 14.00–14.42 support)
ENV PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
RUN git clone --depth 1 https://github.com/ps5-payload-dev/sdk.git /tmp/ps5-sdk \
    && make -C /tmp/ps5-sdk DESTDIR=${PS5_PAYLOAD_SDK} install \
    && rm -rf /tmp/ps5-sdk

WORKDIR /workspace

# Default command builds ViceMenu.elf first, then embeds it into ViceLoader.elf
CMD ["sh", "-c", "make -C ViceMenu CLANG=clang LD=ld.lld && make -C ViceLoader PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk"]
