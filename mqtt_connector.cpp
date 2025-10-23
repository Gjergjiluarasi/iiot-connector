#include "mqtt_connector.h"
#include <nlohmann/json.hpp>
#include <iostream>
#include <chrono>
#include <thread>

const std::string MQTTConnector::BROKER_ADDRESS = "tcp://mqtt.eclipseprojects.io:1883";
const std::string MQTTConnector::TOPIC = "waam/data";

MQTTConnector::MQTTConnector() : running(false) {
    client = std::make_unique<mqtt::async_client>(BROKER_ADDRESS, "waam_client");
}

MQTTConnector::~MQTTConnector() {
    stop();
}

void MQTTConnector::publishLoop() {
    using json = nlohmann::json;
    
    while (running) {
        try {
            // Convert process variables to JSON
            json payload;
            for (const auto& [key, value] : process_variables) {
                std::visit([&payload, &key](const auto& val) {
                    payload[key] = val;
                }, value);
            }
            
            // Publish the payload
            std::string payload_str = payload.dump();
            auto msg = mqtt::make_message(TOPIC, payload_str);
            msg->set_qos(1);
            
            client->publish(msg)->wait_for(std::chrono::seconds(10));
            
            std::cout << "MQTT published to topic: " << TOPIC << std::endl;
            
        } catch (const mqtt::exception& exc) {
            std::cerr << "MQTT Error: " << exc.what() << std::endl;
        } catch (const std::exception& exc) {
            std::cerr << "Error: " << exc.what() << std::endl;
        }
        
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

void MQTTConnector::start() {
    try {
        // Connect options
        mqtt::connect_options conn_opts;
        conn_opts.set_keep_alive_interval(60);
        conn_opts.set_clean_session(true);
        
        // Connect to the MQTT broker
        std::cout << "Connecting to MQTT broker: " << BROKER_ADDRESS << std::endl;
        client->connect(conn_opts)->wait();
        std::cout << "Connected to MQTT broker" << std::endl;
        
        std::cout << "MQTT publishing to topic: " << TOPIC << std::endl;
        
        running = true;
        publish_thread = std::thread(&MQTTConnector::publishLoop, this);
        
        // Keep the main thread alive
        while (running) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
    } catch (const mqtt::exception& exc) {
        std::cerr << "MQTT Error: " << exc.what() << std::endl;
    } catch (const std::exception& exc) {
        std::cerr << "Error: " << exc.what() << std::endl;
    }
}

void MQTTConnector::stop() {
    running = false;
    
    if (publish_thread.joinable()) {
        publish_thread.join();
    }
    
    if (client && client->is_connected()) {
        try {
            client->disconnect()->wait();
            std::cout << "Disconnected from MQTT broker" << std::endl;
        } catch (const mqtt::exception& exc) {
            std::cerr << "Error disconnecting from MQTT broker: " << exc.what() << std::endl;
        }
    }
}