# MANIGLIO ColorSensor TCS34725

Arduino/PlatformIO project for using the TCS34725 RGB color sensor with compatible microcontrollers.

## 📋 Description

This project implements a complete interface for the TCS34725 color sensor, enabling:
- Detection of RGB (Red, Green, Blue) values
- Measurement of ambient light in lux
- Calculation of color temperature in Kelvin
- Reading of the Clear channel for total brightness

## 🔧 Required Hardware

- Arduino-compatible microcontroller (Uno, Nano, Mega, ESP32, ESP8266, etc.)
- TCS34725 RGB Color Sensor
- Connecting wires

## 🔌 Wiring Diagram

| TCS34725 | Arduino |
|----------|---------|
| VIN      | 3.3V or 5V |
| GND      | GND     |
| SDA      | SDA (A4 on Uno/Nano) |
| SCL      | SCL (A5 on Uno/Nano) |
| LED      | (optional) |

**Notes:** 
- The TCS34725 sensor supports both 3.3V and 5V
- Uses the I2C protocol for communication
- The LED pin can be controlled via software to illuminate the object being measured

## 📚 Libraries Used

- **Adafruit TCS34725** - Library for sensor management
- **Adafruit BusIO** - Support library for I2C communication
- **Wire** - Standard Arduino I2C library
