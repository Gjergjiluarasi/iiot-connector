#pragma once

#include "iiot_connector.h"
#include <mqtt/async_client.h>
#include <memory>
#include <thread>
#include <atomic>

class MQTTConnector : public IIoTConnector {
public:
    MQTTConnector();
    virtual ~MQTTConnector();
    
    void start() override;
    void stop();

private:
    void publishLoop();
    
    std::unique_ptr<mqtt::async_client> client;
    std::thread publish_thread;
    std::atomic<bool> running;
    
    static const std::string BROKER_ADDRESS;
    static const std::string TOPIC;
};