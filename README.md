
# Wi-Fi Light Intensity Monitoring System

## Project Overview
This project is an IoT-based light intensity monitoring system
using an ESP32 and an LDR (Light Dependent Resistor) sensor.

The ESP32 reads light intensity and sends sensor data to an
MQTT broker through Wi-Fi.

## Components Used
- ESP32 Development Board
- LDR / Photoresistor Sensor
- Wokwi Simulator

## Technologies
- Arduino C++
- ESP32
- Wi-Fi
- MQTT Protocol
- PubSubClient Library
- Wokwi Simulator

## Working
1. The LDR detects surrounding light intensity.
2. ESP32 reads the analog sensor value.
3. Sensor readings are published through MQTT.
4. Wi-Fi and MQTT connections are automatically retried.
5. Readings are temporarily stored when MQTT is unavailable.
6. Buffered readings are published after reconnection.

## Main Features
- Real-time light monitoring
- Wireless data transmission
- MQTT communication
- Automatic reconnection
- Offline data buffering
- Non-blocking periodic sensor reading

## MQTT Configuration
Broker: broker.hivemq.com
Port: 1883
Protocol: MQTT

Topic: upstart/ldrmonitor/your_unique_id/data

## Simulation
Wokwi Project: ADD_YOUR_WOKWI_LINK_HERE

## Screenshots
Add circuit, Serial Monitor, MQTT messages, and offline
buffering screenshots in the screenshots folder.

## Learning Outcomes
- ESP32 Wi-Fi communication
- MQTT protocol
- Analog sensor interfacing
- Network reconnection handling
- Offline data buffering
- IoT system development
