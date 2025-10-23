#include "shared_memory_utils.h"
#include <fstream>
#include <stdexcept>
#include <cstring>

using json = nlohmann::json;

json SharedMemoryUtils::loadConfig(const std::string& config_file) {
    std::ifstream file(config_file);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open config file: " + config_file);
    }
    
    json config;
    file >> config;
    return config;
}

void SharedMemoryUtils::setMemoryOffsets(std::vector<ProcessVariable>& process_variables) {
    size_t offset_counter = 0;
    for (auto& var : process_variables) {
        var.offset = offset_counter;
        offset_counter += var.size * 4; // Each element is 4 bytes
    }
}

size_t SharedMemoryUtils::getTotalMemorySize(const std::vector<ProcessVariable>& process_variables) {
    size_t total_memory_size = 0;
    for (const auto& var : process_variables) {
        total_memory_size += var.size * 4;
    }
    return total_memory_size;
}

const ProcessVariable* SharedMemoryUtils::findVariable(const std::vector<ProcessVariable>& process_variables, 
                                                      const std::string& variable_name) {
    for (const auto& var : process_variables) {
        if (var.name == variable_name) {
            return &var;
        }
    }
    return nullptr;
}

void SharedMemoryUtils::writeVariable(void* shm, const std::vector<ProcessVariable>& process_variables, 
                                     const std::string& variable_name, const void* value) {
    const ProcessVariable* variable = findVariable(process_variables, variable_name);
    if (!variable) {
        throw std::runtime_error("Variable not found: " + variable_name);
    }
    
    char* shm_ptr = static_cast<char*>(shm);
    
    if (variable->type == "float") {
        std::memcpy(shm_ptr + variable->offset, value, sizeof(float));
    } else if (variable->type == "int") {
        std::memcpy(shm_ptr + variable->offset, value, sizeof(int));
    } else if (variable->type == "bool") {
        std::memcpy(shm_ptr + variable->offset, value, sizeof(bool));
    }
}

void SharedMemoryUtils::readVariable(const void* shm, const std::vector<ProcessVariable>& process_variables, 
                                    const std::string& variable_name, void* value) {
    const ProcessVariable* variable = findVariable(process_variables, variable_name);
    if (!variable) {
        throw std::runtime_error("Variable not found: " + variable_name);
    }
    
    const char* shm_ptr = static_cast<const char*>(shm);
    
    if (variable->type == "float") {
        std::memcpy(value, shm_ptr + variable->offset, sizeof(float));
    } else if (variable->type == "int") {
        std::memcpy(value, shm_ptr + variable->offset, sizeof(int));
    } else if (variable->type == "bool") {
        std::memcpy(value, shm_ptr + variable->offset, sizeof(bool));
    }
}

template<typename T>
T SharedMemoryUtils::readVariableTyped(const void* shm, const std::vector<ProcessVariable>& process_variables, 
                                      const std::string& variable_name) {
    T value{};
    readVariable(shm, process_variables, variable_name, &value);
    return value;
}

template<typename T>
void SharedMemoryUtils::writeVariableTyped(void* shm, const std::vector<ProcessVariable>& process_variables, 
                                          const std::string& variable_name, const T& value) {
    writeVariable(shm, process_variables, variable_name, &value);
}

// Explicit template instantiations
template float SharedMemoryUtils::readVariableTyped<float>(const void*, const std::vector<ProcessVariable>&, const std::string&);
template int SharedMemoryUtils::readVariableTyped<int>(const void*, const std::vector<ProcessVariable>&, const std::string&);
template bool SharedMemoryUtils::readVariableTyped<bool>(const void*, const std::vector<ProcessVariable>&, const std::string&);

template void SharedMemoryUtils::writeVariableTyped<float>(void*, const std::vector<ProcessVariable>&, const std::string&, const float&);
template void SharedMemoryUtils::writeVariableTyped<int>(void*, const std::vector<ProcessVariable>&, const std::string&, const int&);
template void SharedMemoryUtils::writeVariableTyped<bool>(void*, const std::vector<ProcessVariable>&, const std::string&, const bool&);