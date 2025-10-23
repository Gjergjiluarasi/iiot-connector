#!/bin/bash

# Build script for C++ IIoT Connector
# This script installs dependencies and builds the application

set -e

echo "Building C++ IIoT Connector..."

# Check if we're on Ubuntu/Debian
if command -v apt-get >/dev/null 2>&1; then
    echo "Installing system dependencies..."
    sudo apt-get update
    sudo apt-get install -y \
        build-essential \
        cmake \
        git \
        pkg-config \
        libssl-dev \
        nlohmann-json3-dev
fi

# Create temporary directory for building dependencies
TEMP_DIR=$(mktemp -d)
echo "Using temporary directory: $TEMP_DIR"

# Build open62541
echo "Building open62541..."
cd "$TEMP_DIR"
git clone https://github.com/open62541/open62541.git
cd open62541
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release \
      -DUA_ENABLE_AMALGAMATION=ON \
      -DCMAKE_INSTALL_PREFIX=/usr/local ..
make -j$(nproc)
sudo make install

# Build Paho MQTT C library
echo "Building Paho MQTT C..."
cd "$TEMP_DIR"
git clone https://github.com/eclipse/paho.mqtt.c.git
cd paho.mqtt.c
mkdir build && cd build
cmake -DPAHO_ENABLE_TESTING=OFF \
      -DPAHO_BUILD_STATIC=ON \
      -DPAHO_BUILD_SHARED=ON \
      -DPAHO_WITH_SSL=ON \
      -DCMAKE_INSTALL_PREFIX=/usr/local ..
make -j$(nproc)
sudo make install

# Update library cache after C library installation
sudo ldconfig

# Build Paho MQTT C++ library
echo "Building Paho MQTT C++..."
cd "$TEMP_DIR"
git clone https://github.com/eclipse/paho.mqtt.cpp.git
cd paho.mqtt.cpp
mkdir build && cd build
cmake -DPAHO_BUILD_STATIC=ON \
      -DPAHO_BUILD_SHARED=ON \
      -DPAHO_WITH_SSL=ON \
      -Dpaho-mqtt3_DIR=/usr/local/lib/cmake/eclipse-paho-mqtt-c \
      -DCMAKE_INSTALL_PREFIX=/usr/local ..
make -j$(nproc)
sudo make install

# Update library cache
sudo ldconfig

# Return to project directory
cd "$(dirname "$0")"

# Create build directory
echo "Building application..."
mkdir -p build
cd build

# Configure and build
cmake ..
make -j$(nproc)

# Clean up temporary directory
rm -rf "$TEMP_DIR"

echo "Build completed successfully!"
echo "Executable: $(pwd)/iiot_connector"
echo ""
echo "Usage:"
echo "  export IIOT_PROTOCOL=opcua && ./iiot_connector"
echo "  export IIOT_PROTOCOL=mqtt && ./iiot_connector"