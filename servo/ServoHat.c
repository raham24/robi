#include<stdio.h>
#include<bcm2835.h>
#include"ServoHat.h"
#include"../common/PWM.h"

/*
ServoHat.c - Implementation of Servo HAT control

This file implements servo control functions for the Adafruit Servo HAT.
The Servo HAT uses the PCA9685 PWM chip at I2C address 0x40.

Servo control basics:
- Standard servos operate at 50Hz (20ms period)
- Pulse width of 1ms (1000μs) = 0 degrees
- Pulse width of 1.5ms (1500μs) = 90 degrees (center)
- Pulse width of 2ms (2000μs) = 180 degrees

PCA9685 timing calculations at 50Hz:
- Period = 20ms = 20,000μs
- 12-bit resolution = 4096 steps
- Each step = 20,000μs / 4096 = 4.88μs per step
- 1ms pulse = 1000μs / 4.88μs ≈ 205 steps
- 2ms pulse = 2000μs / 4.88μs ≈ 410 steps
*/

// Servo HAT I2C address
#define SERVO_HAT_ADDRESS 0x40

// PWM frequency for servos (50Hz standard)
#define SERVO_FREQUENCY 50

/*
Initialize the Servo HAT hardware.
Sets up the PWM chip at address 0x40 with 50Hz frequency.
*/
void initServoHat() {
	printf("Initializing Servo HAT at address 0x%02x...\n", SERVO_HAT_ADDRESS);

	// Initialize PWM chip at servo HAT address
	PWMInit(SERVO_HAT_ADDRESS);

	// Set frequency to 50Hz for standard servos
	setPWMFreq(SERVO_FREQUENCY);

	printf("Servo HAT initialized at 50Hz\n");
}

/*
Initialize a servo on a specific channel.
*/
Servo initServo(unsigned char channel, int min_pulse, int max_pulse) {
	Servo servo;

	if (channel > 15) {
		printf("Warning: Invalid servo channel %d (valid range 0-15)\n", channel);
		channel = 0;
	}

	servo.channel = channel;
	servo.min_pulse = min_pulse;
	servo.max_pulse = max_pulse;
	servo.current_angle = 90;  // Default to center position

	printf("Servo initialized on channel %d (pulse range: %d-%d μs)\n",
	       channel, min_pulse, max_pulse);

	return servo;
}

/*
Convert microseconds to PWM steps for 50Hz operation.
At 50Hz, period is 20ms = 20,000μs
With 4096 steps per period: each step = 20,000 / 4096 = 4.88μs
*/
static int microsecondsToSteps(int microseconds) {
	// Calculate steps: (microseconds * 4096) / 20000
	// Simplified: (microseconds * 4096) / 20000 ≈ microseconds / 4.88
	return (microseconds * 4096) / 20000;
}

/*
Set servo pulse width directly in microseconds.
*/
void setServoPulse(Servo* servo, int pulse_us) {
	// Clamp pulse width to reasonable range
	if (pulse_us < 500) pulse_us = 500;
	if (pulse_us > 2500) pulse_us = 2500;

	// Convert microseconds to PWM steps
	int pwm_value = microsecondsToSteps(pulse_us);

	// Set PWM: on at step 0, off at calculated step
	setPWM(servo->channel, 0, pwm_value);

	printf("Servo channel %d: pulse=%dμs (PWM=%d/4096)\n",
	       servo->channel, pulse_us, pwm_value);
}

/*
Set servo to a specific angle (0-180 degrees).
Maps the angle to pulse width based on servo calibration.
*/
void setServoAngle(Servo* servo, int angle) {
	// Clamp angle to valid range
	if (angle < 0) angle = 0;
	if (angle > 180) angle = 180;

	// Map angle to pulse width
	// Linear interpolation: pulse = min_pulse + (angle / 180) * (max_pulse - min_pulse)
	int pulse_range = servo->max_pulse - servo->min_pulse;
	int pulse_us = servo->min_pulse + (angle * pulse_range) / 180;

	servo->current_angle = angle;

	printf("Servo channel %d: angle=%d° ", servo->channel, angle);
	setServoPulse(servo, pulse_us);
}

/*
Release servo (turn off PWM signal).
*/
void releaseServo(Servo* servo) {
	// Set PWM to 0 (no pulse)
	setPWM(servo->channel, 0, 0);

	printf("Servo channel %d released\n", servo->channel);
}