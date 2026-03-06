# Build stage: compile snake_arena with Boost and nlohmann-json
FROM ubuntu:22.04 AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    libboost-all-dev \
    nlohmann-json3-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY CMakeLists.txt .
COPY src/ src/
COPY include/ include/

RUN mkdir -p build && cd build \
    && cmake .. \
    && cmake --build . --config Release -j$(nproc)

# Run stage: minimal image with only the binary and runtime libs
FROM ubuntu:22.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    libstdc++6 \
    libboost-system1.74.0 \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /app/build/snake_arena /app/snake_arena

EXPOSE 8080 9000

ENV HTTP_PORT=8080
ENV WS_PORT=9000

ENTRYPOINT ["/app/snake_arena"]
