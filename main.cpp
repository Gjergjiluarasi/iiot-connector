#include "iiot_connector.h"
#include "opcua_connector.h"
#include "mqtt_connector.h"
#include <iostream>
#include <memory>
#include <cstdlib>
#include <string>
#include <algorithm>
#include <csignal>

std::unique_ptr<IIoTConnector> g_connector;

void signalHandler(int signal) {
    std::cout << "\nReceived signal " << signal << ". Shutting down..." << std::endl;
    
    // Stop the connector gracefully
    if (auto opcua_conn = dynamic_cast<OPCUAConnector*>(g_connector.get())) {
        opcua_conn->stop();
    } else if (auto mqtt_conn = dynamic_cast<MQTTConnector*>(g_connector.get())) {
        mqtt_conn->stop();
    }
    
    exit(0);
}

int main() {
    // Set up signal handling
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    
    try {
        // Get protocol from environment variable
        const char* protocol_env = std::getenv("IIOT_PROTOCOL");
        std::string protocol = protocol_env ? protocol_env : "opcua";
        
        // Convert to lowercase
        std::transform(protocol.begin(), protocol.end(), protocol.begin(), ::tolower);
        
        // Create appropriate connector
        if (protocol == "opcua") {
            g_connector = std::make_unique<OPCUAConnector>();
        } else if (protocol == "mqtt") {
            g_connector = std::make_unique<MQTTConnector>();
        } else {
            std::cerr << "Unsupported IIOT_PROTOCOL: " << protocol << std::endl;
            return 1;
        }
        
        // Start the connector
        g_connector->start();
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}