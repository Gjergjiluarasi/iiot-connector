cmake_minimum_required(VERSION 3.16)
project(iiot_connector)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

# Find nlohmann/json
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    find_path(NLOHMANN_JSON_INCLUDE_DIR nlohmann/json.hpp)
    if(NLOHMANN_JSON_INCLUDE_DIR)
        add_library(nlohmann_json::nlohmann_json INTERFACE IMPORTED)
        target_include_directories(nlohmann_json::nlohmann_json INTERFACE ${NLOHMANN_JSON_INCLUDE_DIR})
    endif()
endif()

# Find open62541
pkg_check_modules(OPEN62541 open62541)
if(NOT OPEN62541_FOUND)
    find_path(OPEN62541_INCLUDE_DIR open62541/server.h)
    find_library(OPEN62541_LIBRARY open62541)
    if(OPEN62541_INCLUDE_DIR AND OPEN62541_LIBRARY)
        set(OPEN62541_FOUND TRUE)
        set(OPEN62541_LIBRARIES ${OPEN62541_LIBRARY})
        set(OPEN62541_INCLUDE_DIRS ${OPEN62541_INCLUDE_DIR})
    endif()
endif()

# Find Paho MQTT C++ library
find_library(PAHO_MQTT_CPP_LIBRARY paho-mqttpp3)
find_library(PAHO_MQTT_C_LIBRARY paho-mqtt3a)
if(NOT PAHO_MQTT_CPP_LIBRARY OR NOT PAHO_MQTT_C_LIBRARY)
    message(FATAL_ERROR "Paho MQTT libraries not found. Please install libpaho-mqtt-dev and libpaho-mqttpp-dev")
endif()

# Include directories
if(OPEN62541_FOUND)
    include_directories(${OPEN62541_INCLUDE_DIRS})
else()
    message(FATAL_ERROR "open62541 not found. Please install libopen62541-dev or build from source.")
endif()

# Add executable - supports both OPC UA and MQTT
add_executable(iiot_connector
    main.cpp
    iiot_connector.cpp
    opcua_connector.cpp
    mqtt_connector.cpp
    shared_memory_utils.cpp
)

# Link libraries
target_link_libraries(iiot_connector
    ${OPEN62541_LIBRARIES}
    ${PAHO_MQTT_CPP_LIBRARY}
    ${PAHO_MQTT_C_LIBRARY}
    nlohmann_json::nlohmann_json
    Threads::Threads
    rt  # For shared memory
)

# Compiler flags
if(OPEN62541_CFLAGS_OTHER)
    target_compile_options(iiot_connector PRIVATE ${OPEN62541_CFLAGS_OTHER})
endif()

# Install
install(TARGETS iiot_connector DESTINATION bin)