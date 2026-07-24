# IoT Room Monitoring System

This project implements an IoT system for monitoring microclimate and safety conditions in a room.  
The system is based on an ESP32-based WiBLEN board, which reads sensor data and sends it to a Node-RED application using MQTT communication.

## Project Description

The system monitors:

- Temperature
- Humidity
- Gas level
- Flame detection
- Overall system status

Sensor readings are packed into a JSON message and published over WiFi to an MQTT broker.  
Node-RED receives the MQTT messages, displays the data on a dashboard and stores the readings in an SQLite database.

## Hardware Components

- WiBLEN / ESP32 development board
- Temp&Hum Click sensor with HTS221
- MQ135 gas sensor
- Flame sensor
- Voltage divider for safe analog input connection

## Technologies Used

- C / C++
- Arduino IDE
- ESP32 WiFi
- MQTT
- JSON
- Node-RED
- Node-RED Dashboard
- SQLite
- I2C communication
- Analog and digital sensor reading

## System Architecture

```text
Sensors → WiBLEN/ESP32 → WiFi/MQTT → Node-RED → Dashboard
                                             │
                                             └── SQLite Database
