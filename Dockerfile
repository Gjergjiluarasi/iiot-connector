# Use multi-stage build to keep final image small
FROM ubuntu:22.04 as builder

# Install build dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libssl-dev \
    nlohmann-json3-dev \
    python3 \
    && rm -rf /var/lib/apt/lists/*

# Build open62541
WORKDIR /tmp
RUN git clone https://github.com/open62541/open62541.git && \
    cd open62541 && \
    mkdir build && cd build && \
    cmake -DCMAKE_BUILD_TYPE=Release \
          -DUA_ENABLE_AMALGAMATION=ON \
          -DCMAKE_INSTALL_PREFIX=/usr/local .. && \
    make -j$(nproc) && \
    make install

# Build Paho MQTT C library
RUN git clone https://github.com/eclipse/paho.mqtt.c.git && \
    cd paho.mqtt.c && \
    mkdir build && cd build && \
    cmake -DPAHO_ENABLE_TESTING=OFF \
          -DPAHO_BUILD_STATIC=ON \
          -DPAHO_BUILD_SHARED=ON \
          -DPAHO_WITH_SSL=ON \
          -DCMAKE_INSTALL_PREFIX=/usr/local .. && \
    make -j$(nproc) && \
    make install && \
    ldconfig

# Build Paho MQTT C++ library
RUN git clone https://github.com/eclipse/paho.mqtt.cpp.git && \
    cd paho.mqtt.cpp && \
    mkdir build && cd build && \
    cmake -DPAHO_BUILD_STATIC=ON \
          -DPAHO_BUILD_SHARED=ON \
          -DCMAKE_PREFIX_PATH=/usr/local \
          -DCMAKE_INSTALL_PREFIX=/usr/local .. && \
    make -j$(nproc) && \
    make install

# Copy application source
WORKDIR /app
COPY . .

# Build the application
RUN mkdir build && cd build && \
    cmake .. && \
    make -j$(nproc)

# Runtime stage
FROM ubuntu:22.04

# Install runtime dependencies
RUN apt-get update && apt-get install -y \
    libssl3 \
    && rm -rf /var/lib/apt/lists/*

# Create app directory
WORKDIR /app

# Create logs directory
RUN mkdir -p /app/logs

# Copy built application and configuration
COPY --from=builder /app/build/iiot_connector /app/
COPY --from=builder /app/process_variables.json /app/

# Copy shared libraries from builder
COPY --from=builder /usr/local/lib/libopen62541.so* /usr/local/lib/
COPY --from=builder /usr/local/lib/libpaho-mqtt* /usr/local/lib/

# Update library cache
RUN ldconfig

# Set environment variables
ENV IIOT_PROTOCOL=${IIOT_PROTOCOL:-opcua}
ENV PROCESS_VARIABLES_FILE_PATH=${PROCESS_VARIABLES_FILE_PATH:-/app/process_variables.json}
ENV LOGFILE=${LOGFILE:-/app/logs/connector_iiot.log}
ENV LOGGING_LEVEL=${LOGGING_LEVEL:-CRITICAL}
ENV OPCUA_SERVER_HOST=${OPCUA_SERVER_HOST:-0.0.0.0}
ENV OPCUA_SERVER_PORT=${OPCUA_SERVER_PORT:-4840}
ENV OPCUA_ENDPOINT_URL=${OPCUA_ENDPOINT_URL:-opc.tcp://0.0.0.0:4840}

# Expose OPC UA port
EXPOSE 4840

# Run the application
CMD ["./iiot_connector"]