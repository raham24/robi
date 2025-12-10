#include<stdio.h>
#include<bcm2835.h>
#include"../common/I2C.h"

#ifndef DISTANCE_SENSOR
#define DISTANCE_SENSOR

/*
DistanceSensor.h - IR/Ultrasonic Distance Sensor interface

This module provides control for distance sensors using GPIO pins
for trigger and echo (typical HC-SR04 style ultrasonic sensors).

Hardware connections (from sensor.py):
- I2C Address: 0x70 (if I2C-based sensor)
- Trig Pin: GPIO 23 (BCM numbering)
- Echo Pin: GPIO 24 (BCM numbering)

Ultrasonic sensor operation:
1. Send 10μs pulse on Trig pin
2. Sensor sends 8 ultrasonic pulses at 40kHz
3. Echo pin goes HIGH when pulse is sent
4. Echo pin goes LOW when echo is received
5. Distance = (echo_time * speed_of_sound) / 2
6. Speed of sound ≈ 343 m/s = 0.0343 cm/μs
*/

typedef struct DISTANCE_SENSOR {
	unsigned char trig_pin;      // BCM GPIO pin for trigger
	unsigned char echo_pin;      // BCM GPIO pin for echo
	int i2c_address;             // I2C address (0x70)
	float last_distance_cm;      // Last measured distance in cm
} DistanceSensor;

/*
Initialize the distance sensor.
Sets up GPIO pins for Trig and Echo, and I2C if needed.

Parameters:
- trig_pin: GPIO pin number for trigger (BCM numbering, e.g., 23)
- echo_pin: GPIO pin number for echo (BCM numbering, e.g., 24)
- i2c_address: I2C address if sensor uses I2C (e.g., 0x70)

Returns: Initialized DistanceSensor structure
*/
DistanceSensor initDistanceSensor(unsigned char trig_pin,
                                   unsigned char echo_pin,
                                   int i2c_address);

/*
Measure distance using ultrasonic sensor.
Sends trigger pulse and measures echo response time.

Parameters:
- sensor: Pointer to DistanceSensor structure

Returns: Distance in centimeters (0 if measurement failed)

Measurement range: Typically 2cm - 400cm for HC-SR04
Measurement timeout: 30ms (approx 5 meters max distance)
*/
float measureDistance(DistanceSensor* sensor);

/*
Get the last measured distance without taking a new reading.

Parameters:
- sensor: Pointer to DistanceSensor structure

Returns: Last measured distance in centimeters
*/
float getLastDistance(DistanceSensor* sensor);

/*
Cleanup and release GPIO pins.

Parameters:
- sensor: Pointer to DistanceSensor structure
*/
void cleanupDistanceSensor(DistanceSensor* sensor);

#endif