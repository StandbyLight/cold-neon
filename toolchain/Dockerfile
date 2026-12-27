# fm1-toolchain: everything needed to build Felucca (and firmware forked from it) for the M-VAVE FM-1,
# plus the browser emulator. Nothing is installed on the host; the source tree is mounted at /work.
#
#   docker build -t fm1-toolchain:1 .
# (see ../BUILDING.md)
#
# Contents:
#   - Emscripten 7.0.5 (emcc), Node 24, Python 3.12, gcc        from the emscripten/emsdk base image
#   - JieLi Linux toolchain 20260730.1 (clang 4.0.1, pi32v2)    from cache/, where you put it
#       (https://pkgman.jieliapp.com/s/linux-toolchain); SHA-256 checked below,
#       the value fm1-base pins in tools/toolchain.lock
#   - JieLi AC79 SDK at AC79NN_SDK_V1.2.1_2023-12-13 (Apache-2.0)  sparse git checkout by get_sdk.sh: a GitHub
#       mirror first, gitee last; the files the package needs are
#       hash-checked (the values of felucca-bsp tools/get_sdk.sh and tools/build.py SDK_SHA256)
#   - Pillow, fontTools, numpy                                  the UI font/icon generators

FROM emscripten/emsdk:7.0.5

RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        build-essential xz-utils curl ca-certificates git file \
        python3-pil python3-fonttools python3-numpy \
 && rm -rf /var/lib/apt/lists/*

# --- JieLi toolchain (Linux x86-64 only; needs glibc, libstdc++, libgcc: all in the base image)
ARG JIELI_TC=jieli-linux-toolchains-20260730.1
ARG JIELI_TC_SHA256=a1545cddbc451a06bac43eb5cd96d831470c42a97c5c0b1f98879a20fc7647bd
COPY cache/${JIELI_TC}.tar.xz /tmp/
RUN echo "${JIELI_TC_SHA256}  /tmp/${JIELI_TC}.tar.xz" | sha256sum -c - \
 && mkdir -p /opt/jieli && tar -xJf /tmp/${JIELI_TC}.tar.xz -C /opt/jieli \
 && ln -sfn ${JIELI_TC} /opt/jieli/toolchain && rm /tmp/${JIELI_TC}.tar.xz \
 && /opt/jieli/toolchain/pi32v2/bin/clang --version | head -1

# --- AC79 SDK: the sparse checkout and hash checks of felucca-bsp tools/get_sdk.sh, GitHub mirror first; get_sdk.sh in this directory
COPY get_sdk.sh /usr/local/bin/get_sdk.sh
RUN get_sdk.sh /opt/jieli/ac79-sdk && ls /opt/jieli/ac79-sdk

ENV JIELI_TOOLCHAIN=/opt/jieli/toolchain \
    AC79_SDK=/opt/jieli/ac79-sdk \
    JIELI_DOCKER=0 \
    PYTHONDONTWRITEBYTECODE=1

# the build scripts run the container as the host user, so build/ belongs to them; HOME is /tmp then
RUN chmod -R a+rwX /emsdk/upstream/emscripten/cache && mkdir -p /work
WORKDIR /work
CMD ["/bin/bash"]
