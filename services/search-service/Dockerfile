FROM gcc:13.2-bookworm AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    cmake \
    ninja-build \
    curl \
    unzip \
    tar \
    pkg-config \
    && rm -rf /var/lib/apt/lists/*

ENV VCPKG_ROOT=/opt/vcpkg
ENV PATH=${VCPKG_ROOT}:${PATH}

RUN git clone --depth 1 --branch 2024.04.26 https://github.com/Microsoft/vcpkg.git ${VCPKG_ROOT} \
    && ${VCPKG_ROOT}/bootstrap-vcpkg.sh -disableMetrics

WORKDIR /build

COPY vcpkg.json .
RUN ${VCPKG_ROOT}/vcpkg install --no-print-usage

COPY . .

RUN cmake -B build \
    -DCMAKE_TOOLCHAIN_FILE=${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -GNinja \
    && cmake --build build --parallel $(nproc) \
    && cmake --install build --prefix /install

FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    libssl3 \
    libsasl2-2 \
    libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

COPY --from=builder /install /usr/local

EXPOSE 3007

HEALTHCHECK --interval=15s --timeout=3s --start-period=10s --retries=3 \
    CMD python3 -c "import urllib.request; urllib.request.urlopen('http://localhost:3007/health')" 2>/dev/null || exit 1

ENTRYPOINT ["search-service"]
