# 🚗 IoT Smart Parking System

An IoT-based Smart Parking System developed during my internship at **Redivivus Technologies Pvt. Ltd.** The system automates parking slot detection and gate control using ESP32/NodeMCU, ultrasonic sensors, and cloud-based monitoring through ThingSpeak.

---

## 📌 Project Overview

The objective of this project is to reduce the time required to locate vacant parking spaces by providing real-time parking occupancy data through an IoT-enabled architecture.

The system continuously monitors parking slots using ultrasonic sensors, updates parking availability to the cloud, and automatically controls the entry gate using a servo motor.

---

## ✨ Features

- Real-time parking slot monitoring
- Automatic gate control using Servo Motor
- ESP32/NodeMCU based implementation
- ThingSpeak cloud dashboard integration
- Live occupancy visualization
- Ultrasonic sensor-based vehicle detection
- Wokwi simulation support
- Scalable architecture for larger parking lots

---

## 🛠️ Hardware Components

- ESP32 / NodeMCU
- HC-SR04 Ultrasonic Sensors
- Servo Motor
- LEDs
- Jumper Wires
- Breadboard
- Power Supply

---

## ☁️ Software & Technologies

- Arduino IDE
- ESP32
- ThingSpeak
- Wokwi Simulator
- MQTT (optional implementation)
- Embedded C / Arduino Framework

---

## 🏗️ System Architecture

Vehicle Detection
↓
Ultrasonic Sensors
↓
ESP32 / NodeMCU
↓
ThingSpeak Cloud
↓
Live Dashboard
↓
Automatic Gate Control

---

## 📊 Dashboard

The ThingSpeak dashboard displays:

- Available Parking Slots
- Occupied Parking Slots
- Real-time Sensor Data
- Parking Status Updates

---

## 📷 Simulation

The complete system was first validated using **Wokwi**, allowing hardware testing before physical implementation.

Simulation covered:

- Vehicle detection
- Slot occupancy
- Gate automation
- Cloud communication
- Fault testing

---

## 📁 Repository Structure

```
├── Arduino_Code/
├── Circuit_Diagram/
├── Wokwi_Simulation/
├── Images/
├── Documentation/
└── README.md
```

---

## 🚀 Future Improvements

- Mobile application integration
- QR-based parking access
- RFID authentication
- License Plate Recognition (ANPR)
- Payment Gateway Integration
- AWS IoT Core migration
- Predictive parking analytics using Machine Learning

---

## 📈 Outcomes

- Automated parking slot monitoring
- Reduced manual intervention
- Real-time cloud visualization
- Modular and scalable IoT architecture
- Successful validation through Wokwi simulation

---

## 👨‍💻 Developed During Internship

**Organization:** Redivivus Technologies Pvt. Ltd.

**Role:** IoT Engineering Intern

**Duration:** December 2025 – January 2026

Worked on designing and implementing an IoT-enabled Smart Parking System integrating ESP32, ultrasonic sensors, servo automation, and ThingSpeak cloud monitoring for real-time parking management.

---

## 📜 License

This project is shared for educational and portfolio purposes.
