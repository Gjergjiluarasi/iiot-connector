#pragma once

#include <map>
#include <string>
#include <variant>
#include <memory>

// Type alias for process variable values
using VariableValue = std::variant<float, int, bool>;

// Abstract base class for IIoT connectors
class IIoTConnector {
public:
    IIoTConnector();
    virtual ~IIoTConnector() = default;

    // Pure virtual method to be implemented by derived classes
    virtual void start() = 0;

protected:
    // Process variables storage
    std::map<std::string, VariableValue> process_variables;

private:
    void loadProcessVariables();
};