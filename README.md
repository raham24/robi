# Robi

A Raspberry Pi-based autonomous robot written in C, featuring motor control, servo actuation, sensor integration, and audio feedback.

## Overview

Robi is an embedded robotics project that combines hardware control modules for building an autonomous or remote-controlled robot. The modular architecture separates concerns into distinct components for motors, servos, sensors, and shared utilities.

## Project Structure

```
robi/
├── common/          # Shared utilities and helper functions
├── motor/           # DC motor control module
├── sensor/          # Sensor interface (ultrasonic, IR, etc.)
├── servo/           # Servo motor control
├── main.c           # Main program entry point
├── main.h           # Main header definitions
├── Makefile         # Build configuration
├── obstacle.mp3     # Audio alert for obstacle detection
└── bomboclat.mp3    # Audio feedback file
```

## Prerequisites

- Raspberry Pi (tested on Pi 3/4)
- GCC compiler
- bcm2835 library for GPIO access
- Audio output capability (for MP3 playback)

### Installing bcm2835

```bash
wget http://www.airspayce.com/mikem/bcm2835/bcm2835-1.71.tar.gz
tar zxvf bcm2835-1.71.tar.gz
cd bcm2835-1.71
./configure
make
sudo make check
sudo make install
```

## Building

```bash
make
```

## Running

```bash
sudo ./robi
```

Root privileges are required for GPIO access on Raspberry Pi.

## Hardware Setup

### Pin Configuration

Refer to the header files in each module directory for specific GPIO pin assignments:

- **Motors**: PWM-enabled pins for speed control
- **Servos**: Hardware PWM pins for precise positioning
- **Sensors**: Digital input pins for obstacle detection

## Modules

### Motor Control (motor/)

Handles DC motor operations including forward, reverse, and speed control via PWM.

### Servo Control (servo/)

Manages servo motor positioning for directional control or sensor mounting.

### Sensor Interface (sensor/)

Processes input from sensors (ultrasonic distance, IR proximity, etc.) for obstacle detection and navigation.

### Common Utilities (common/)

Shared functions and definitions used across modules.

## Audio Feedback

The robot provides audio cues during operation:

- `obstacle.mp3` — Plays when an obstacle is detected
- `bomboclat.mp3` — Additional audio feedback

## License

MIT License

## Author

[raham24](https://github.com/raham24)
