#include "opcua_connector.h"
#include <open62541/server_config_default.h>
#include <iostream>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>

const char* OPCUAConnector::SHM_NAME = "/process_variables";

OPCUAConnector::OPCUAConnector() 
    : server(nullptr), shared_memory(nullptr), shm_fd(-1), shm_size(0), running(false) {
    setupLogging();
    std::cout << "[CRITICAL] Starting OPCUAConnector..." << std::endl;
}

OPCUAConnector::~OPCUAConnector() {
    stop();
    if (shared_memory && shared_memory != MAP_FAILED) {
        munmap(shared_memory, shm_size);
    }
    if (shm_fd >= 0) {
        close(shm_fd);
    }
    if (server) {
        UA_Server_delete(server);
    }
}

void OPCUAConnector::setupLogging() {
    // In a full implementation, you would set up proper logging here
    // For now, we'll use std::cout
    std::cout << "[CRITICAL] Script starting..." << std::endl;
}

void OPCUAConnector::createSharedMemory() {
    // Load process variables configuration
    const char* config_path = std::getenv("PROCESS_VARIABLES_FILE_PATH");
    if (!config_path) {
        config_path = "process_variables.json";
    }
    
    auto config = SharedMemoryUtils::loadConfig(config_path);
    std::cout << "[CRITICAL] Loaded process variables configuration" << std::endl;
    
    // Parse process variables
    process_variables_config.clear();
    for (const auto& var_json : config["process_variables"]) {
        ProcessVariable var;
        var.name = var_json["name"];
        var.type = var_json["type"];
        var.size = var_json["size"];
        if (var_json.contains("description")) {
            var.description = var_json["description"];
        }
        process_variables_config.push_back(var);
    }
    
    // Calculate memory offsets
    SharedMemoryUtils::setMemoryOffsets(process_variables_config);
    
    // Calculate shared memory size
    shm_size = SharedMemoryUtils::getTotalMemorySize(process_variables_config);
    std::cout << "[CRITICAL] Calculated shared memory size: " << shm_size << " bytes" << std::endl;
    
    // Create or open shared memory
    shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        // Try to open existing
        shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
        if (shm_fd == -1) {
            throw std::runtime_error("Failed to create or open shared memory");
        }
        std::cout << "[CRITICAL] Shared memory already exists with name: " << SHM_NAME << std::endl;
    } else {
        // Set the size
        if (ftruncate(shm_fd, shm_size) == -1) {
            close(shm_fd);
            throw std::runtime_error("Failed to set shared memory size");
        }
        std::cout << "[CRITICAL] Shared memory created with name: " << SHM_NAME 
                  << " and size: " << shm_size << " bytes" << std::endl;
    }
    
    // Map the shared memory
    shared_memory = mmap(nullptr, shm_size, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shared_memory == MAP_FAILED) {
        close(shm_fd);
        throw std::runtime_error("Failed to map shared memory");
    }
}

void OPCUAConnector::setupOPCUAServer() {
    server = UA_Server_new();
    
    UA_ServerConfig* config = UA_Server_getConfig(server);
    UA_ServerConfig_setMinimal(config, 4840, nullptr);
    
    std::cout << "[CRITICAL] OPC UA Server starting at opc.tcp://0.0.0.0:4840" << std::endl;
}

void OPCUAConnector::addVariablesToServer() {
    // Add namespace
    UA_UInt16 ns_idx = UA_Server_addNamespace(server, "http://waam.example.org");
    
    // Create WAAM object
    UA_NodeId waam_obj_id = UA_NODEID_NUMERIC(ns_idx, 1000);
    UA_ObjectAttributes obj_attr = UA_ObjectAttributes_default;
    obj_attr.displayName = UA_LOCALIZEDTEXT((char*)"en-US", (char*)"WAAM");
    
    UA_Server_addObjectNode(server, waam_obj_id,
                           UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER),
                           UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES),
                           UA_QUALIFIEDNAME(ns_idx, (char*)"WAAM"),
                           UA_NODEID_NUMERIC(0, UA_NS0ID_BASEOBJECTTYPE),
                           obj_attr, nullptr, nullptr);
    
    // Add variables
    UA_UInt32 node_counter = 2000;
    for (const auto& [key, value] : process_variables) {
        UA_NodeId var_id = UA_NODEID_NUMERIC(ns_idx, node_counter++);
        UA_VariableAttributes var_attr = UA_VariableAttributes_default;
        
        var_attr.displayName = UA_LOCALIZEDTEXT((char*)"en-US", const_cast<char*>(key.c_str()));
        var_attr.accessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
        
        // Set initial value based on type
        UA_Variant initial_value;
        UA_Variant_init(&initial_value);
        
        std::visit([&initial_value](const auto& val) {
            using T = std::decay_t<decltype(val)>;
            if constexpr (std::is_same_v<T, float>) {
                UA_Float temp = val;
                UA_Variant_setScalar(&initial_value, &temp, &UA_TYPES[UA_TYPES_FLOAT]);
            } else if constexpr (std::is_same_v<T, int>) {
                UA_Int32 temp = val;
                UA_Variant_setScalar(&initial_value, &temp, &UA_TYPES[UA_TYPES_INT32]);
            } else if constexpr (std::is_same_v<T, bool>) {
                UA_Boolean temp = val;
                UA_Variant_setScalar(&initial_value, &temp, &UA_TYPES[UA_TYPES_BOOLEAN]);
            }
        }, value);
        
        var_attr.value = initial_value;
        
        UA_Server_addVariableNode(server, var_id, waam_obj_id,
                                 UA_NODEID_NUMERIC(0, UA_NS0ID_HASCOMPONENT),
                                 UA_QUALIFIEDNAME(ns_idx, const_cast<char*>(key.c_str())),
                                 UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE),
                                 var_attr, nullptr, nullptr);
        
        variable_nodes[key] = var_id;
        
        std::cout << "[CRITICAL] Added variable '" << key << "' with initial value: ";
        std::visit([](const auto& val) { std::cout << val; }, value);
        std::cout << std::endl;
    }
}

void OPCUAConnector::runServerLoop() {
    int counter = 0;
    
    while (running) {
        // Update variables from shared memory
        for (const auto& [key, node_id] : variable_nodes) {
            try {
                // Find the process variable configuration
                const ProcessVariable* var_config = nullptr;
                for (const auto& var : process_variables_config) {
                    if (var.name == key) {
                        var_config = &var;
                        break;
                    }
                }
                
                if (var_config) {
                    UA_Variant new_value;
                    UA_Variant_init(&new_value);
                    
                    if (var_config->type == "float") {
                        float value = SharedMemoryUtils::readVariableTyped<float>(
                            shared_memory, process_variables_config, key);
                        UA_Variant_setScalar(&new_value, &value, &UA_TYPES[UA_TYPES_FLOAT]);
                    } else if (var_config->type == "int") {
                        int value = SharedMemoryUtils::readVariableTyped<int>(
                            shared_memory, process_variables_config, key);
                        UA_Int32 ua_value = value;
                        UA_Variant_setScalar(&new_value, &ua_value, &UA_TYPES[UA_TYPES_INT32]);
                    } else if (var_config->type == "bool") {
                        bool value = SharedMemoryUtils::readVariableTyped<bool>(
                            shared_memory, process_variables_config, key);
                        UA_Boolean ua_value = value;
                        UA_Variant_setScalar(&new_value, &ua_value, &UA_TYPES[UA_TYPES_BOOLEAN]);
                    }
                    
                    UA_Server_writeValue(server, node_id, new_value);
                }
            } catch (const std::exception& e) {
                std::cerr << "[ERROR] Error updating variable '" << key << "': " << e.what() << std::endl;
            }
        }
        
        // Update counter 
        counter = (counter + 1) % 100;
        if (variable_nodes.find("counter") != variable_nodes.end()) {
            UA_Variant counter_value;
            UA_Variant_init(&counter_value);
            UA_Int32 ua_counter = counter;
            UA_Variant_setScalar(&counter_value, &ua_counter, &UA_TYPES[UA_TYPES_INT32]);
            UA_Server_writeValue(server, variable_nodes["counter"], counter_value);
        }
        
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

void OPCUAConnector::start() {
    try {
        createSharedMemory();
        setupOPCUAServer();
        addVariablesToServer();
        
        // Start the server
        UA_StatusCode status = UA_Server_run_startup(server);
        if (status != UA_STATUSCODE_GOOD) {
            throw std::runtime_error("Failed to start OPC UA server");
        }
        
        std::cout << "[CRITICAL] OPC UA Server started at opc.tcp://0.0.0.0:4840" << std::endl;
        
        running = true;
        
        // Run the server loop in a separate thread
        server_thread = std::thread([this]() {
            while (running) {
                UA_Server_run_iterate(server, false);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        });
        
        // Run the variable update loop in the main thread
        runServerLoop();
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Exception in OPCUAConnector: " << e.what() << std::endl;
    }
}

void OPCUAConnector::stop() {
    running = false;
    
    if (server_thread.joinable()) {
        server_thread.join();
    }
    
    if (server) {
        UA_Server_run_shutdown(server);
        std::cout << "[CRITICAL] OPC UA Server stopped." << std::endl;
    }
}