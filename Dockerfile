# Build LuaGuard for Linux GMod servers (64-bit)
FROM ubuntu:22.04 AS builder

# Install build tools
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    g++ \
    binutils \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
COPY . .

# Create build directory and compile
RUN mkdir -p build && cd build && \
    cmake -DCMAKE_BUILD_TYPE=Release .. && \
    make -j$(nproc)

# Final stage - minimal image with just the output
FROM alpine:latest

# Copy the built binary to /output
WORKDIR /output
COPY --from=builder /build/build/gmsv_luaguard_linux64.dll .

# Keep container running so you can copy files out
CMD ["cat", "/output/gmsv_luaguard_linux64.dll"]