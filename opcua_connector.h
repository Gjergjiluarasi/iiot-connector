#pragma once

#include "iiot_connector.h"
#include "shared_memory_utils.h"
#include <open62541/server.h>
#include <vector>
#include <map>
#include <memory>
#include <thread>
#include <atomic>

class OPCUAConnector : public IIoTConnector {
public:
    OPCUAConnector();
    virtual ~OPCUAConnector();
    
    void start() override;
    void stop();

private:
    void setupLogging();
    void createSharedMemory();
    void setupOPCUAServer();
    void addVariablesToServer();
    void runServerLoop();
    
    UA_Server* server;
    std::vector<ProcessVariable> process_variables_config;
    std::map<std::string, UA_NodeId> variable_nodes;
    void* shared_memory;
    int shm_fd;
    size_t shm_size;
    std::atomic<bool> running;
    std::thread server_thread;
    
    static const char* SHM_NAME;
};