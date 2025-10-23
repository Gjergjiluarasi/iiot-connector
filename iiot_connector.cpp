#include "iiot_connector.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
#include <iostream>

using json = nlohmann::json;

IIoTConnector::IIoTConnector() {
    loadProcessVariables();
}

void IIoTConnector::loadProcessVariables() {
    // Get the directory of the current executable
    std::filesystem::path config_path = std::filesystem::current_path() / "process_variables.json";
    
    // Load process variables from JSON config
    std::ifstream config_file(config_path);
    if (!config_file.is_open()) {
        throw std::runtime_error("Could not open process_variables.json");
    }
    
    json config;
    config_file >> config;
    
    // Initialize process variables based on their types
    for (const auto& var : config["process_variables"]) {
        std::string name = var["name"];
        std::string type = var["type"];
        
        if (type == "float") {
            process_variables[name] = 0.0f;
        } else if (type == "bool") {
            process_variables[name] = false;
        } else if (type == "int") {
            process_variables[name] = 0;
        } else {
            process_variables[name] = 0.0f; // Default to float
        }
        
        std::cout << "Initialized process variable '" << name 
                  << "' of type '" << type << "' with default value: ";
        
        std::visit([](const auto& value) {
            std::cout << value;
        }, process_variables[name]);
        
        std::cout << std::endl;
    }
}