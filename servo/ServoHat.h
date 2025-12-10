#include<stdio.h>
#include<bcm2835.h>
#include"../common/PWM.h"

#ifndef SERVO_HAT
#define SERVO_HAT

/*
ServoHat.h - Servo control interface for Adafruit Servo HAT

This module provides control for standard hobby servos using the PCA9685
PWM chip on the Adafruit Servo HAT. The servo HAT uses I2C address 0x40
and provides 16 channels (0-15) for servo control.

Standard servos:
- Operate at 50Hz (20ms period)
- Use pulse widths of 1-2ms for 0-180 degree range
- Neutral position (90°) is typically 1.5ms
*/

typedef struct SERVO {
	unsigned char channel;  // PWM channel (0-15)
	int min_pulse;          // Minimum pulse width in microseconds (typically 1000)
	int max_pulse;          // Maximum pulse width in microseconds (typically 2000)
	int current_angle;      // Current servo angle (0-180)
} Servo;

/*
Initialize the Servo HAT hardware.
Sets up PWM at 50Hz frequency for standard servo control.
Uses I2C address 0x40 (default for Adafruit Servo HAT).
*/
void initServoHat();

/*
Initialize a servo on a specific channel.
Parameters:
- channel: PWM channel (0-15)
- min_pulse: Minimum pulse width in microseconds (default 1000 for 0°)
- max_pulse: Maximum pulse width in microseconds (default 2000 for 180°)

Returns: Initialized Servo structure
*/
Servo initServo(unsigned char channel, int min_pulse, int max_pulse);

/*
Set servo to a specific angle.
Parameters:
- servo: Pointer to Servo structure
- angle: Desired angle in degrees (0-180)

The function automatically maps the angle to the appropriate pulse width
based on the servo's min_pulse and max_pulse calibration values.
*/
void setServoAngle(Servo* servo, int angle);

/*
Set servo pulse width directly in microseconds.
Parameters:
- servo: Pointer to Servo structure
- pulse_us: Pulse width in microseconds (typically 1000-2000)

This provides low-level control for servo calibration and tuning.
*/
void setServoPulse(Servo* servo, int pulse_us);

/*
Release servo (stop sending PWM signal).
Parameters:
- servo: Pointer to Servo structure

This turns off the PWM output, allowing the servo to move freely.
Useful for reducing power consumption and servo stress.
*/
void releaseServo(Servo* servo);

#endif