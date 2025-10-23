#pragma once

#include <string>
#include <vector>
#include <memory>
#include <nlohmann/json.hpp>

struct ProcessVariable {
    std::string name;
    std::string type;
    int size;
    size_t offset;
    std::string description;
};

// Shared memory utilities
class SharedMemoryUtils {
public:
    static nlohmann::json loadConfig(const std::string& config_file);
    static void setMemoryOffsets(std::vector<ProcessVariable>& process_variables);
    static size_t getTotalMemorySize(const std::vector<ProcessVariable>& process_variables);
    static void writeVariable(void* shm, const std::vector<ProcessVariable>& process_variables, 
                             const std::string& variable_name, const void* value);
    static void readVariable(const void* shm, const std::vector<ProcessVariable>& process_variables, 
                            const std::string& variable_name, void* value);
    
    template<typename T>
    static T readVariableTyped(const void* shm, const std::vector<ProcessVariable>& process_variables, 
                              const std::string& variable_name);
    
    template<typename T>
    static void writeVariableTyped(void* shm, const std::vector<ProcessVariable>& process_variables, 
                                  const std::string& variable_name, const T& value);

private:
    static const ProcessVariable* findVariable(const std::vector<ProcessVariable>& process_variables, 
                                              const std::string& variable_name);
};