# C++ IIoT Connector

This is a C++ based IIoT connector application. It provides OPC UA and MQTT connectivity for industrial IoT applications.
It uses shared memory as interprocess communication mechanism to the rest of the existing system(s).

## Dependencies

### Required Libraries

1. **open62541** - OPC UA library
  
2. **Eclipse Paho MQTT C++** - MQTT client library
 
3. **nlohmann/json** - JSON parsing library
 
## Building

1. Build and run with docker:
   ```bash
   docker compose up
   ```

## Usage

### Environment Variables

- `IIOT_PROTOCOL`: Set to "opcua" or "mqtt" (default: "opcua")
- `PROCESS_VARIABLES_FILE_PATH`: Path to process variables JSON file (default: "process_variables.json")

### Running

1. **OPC UA Connector**:
   ```bash
   export IIOT_PROTOCOL=opcua
   ./iiot_connector
   ```
   
   The OPC UA server will start on `opc.tcp://0.0.0.0:4840`

2. **MQTT Connector**:
   ```bash
   export IIOT_PROTOCOL=mqtt
   ./iiot_connector
   ```
   
   Will publish to topic `waam/data` on `mqtt.eclipseprojects.io:1883`

## Architecture

### Class Hierarchy

- `IIoTConnector` (abstract base class)
  - `OPCUAConnector` - OPC UA server implementation
  - `MQTTConnector` - MQTT client implementation

### Key Components

1. **Shared Memory Management**: Uses POSIX shared memory (`shm_open`/`mmap`) for inter-process communication
2. **Process Variables**: Loaded from JSON configuration file
3. **Thread Safety**: Uses atomic variables and proper synchronization
4. **Signal Handling**: Graceful shutdown on SIGINT/SIGTERM

### Features

- **OPC UA Server**: 
  - Serves process variables as OPC UA nodes
  - Real-time updates from shared memory
  - Namespace: `http://waam.example.org`
  
- **MQTT Client**:
  - Publishes process variables as JSON
  - Configurable broker and topic
  - QoS level 1 messaging

- **Shared Memory**:
  - Cross-process variable sharing
  - Type-safe read/write operations
  - Automatic memory layout calculation

## Configuration

The `process_variables.json` file defines the available process variables:

```json
{
  "process_variables": [
    {
      "name": "X_mm",
      "type": "float",
      "size": 1
    },
    {
      "name": "counter",
      "type": "int", 
      "size": 1
    }
  ]
}
```

Supported types: `float`, `int`, `bool`


## Docker Support

To maintain Docker compatibility, you can create a multi-stage Dockerfile:

```dockerfile
FROM ubuntu:22.04 as builder

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    libopen62541-dev \
    nlohmann-json3-dev \
    git

# Build Paho MQTT libraries...
# Copy source and build...

FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    libopen62541-1 \
    && rm -rf /var/lib/apt/lists/*

COPY --from=builder /app/build/iiot_connector /app/
COPY process_variables.json /app/

WORKDIR /app
CMD ["./iiot_connector"]
```

## Testing

To test the IIoT Connector run the docker container and use an OPC UA Client application like UAExpert to connect to the OPC UA server.
After connecting the test counter variable should be intrementing every 1 second.