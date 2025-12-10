#include<stdio.h>
#include<bcm2835.h>
#include"MotorHat.h"
#include"../common/PWM.h"

/*
MotorHat.c - Implementation of Motor HAT control

This file implements the motor control functions that interface with the
PWM chip (PCA9685) on the Adafruit Motor HAT. It provides the low-level
motor control functions used by the Robot class.
*/

// Define the global motors array (instantiation)
motor motors[2];

/*
Initialize the Motor HAT hardware.
Sets up PWM frequencies and initial motor states.
*/
void initHat() {
	printf("Initializing Motor HAT...\n");
	
	// Initialize PWM at default frequency (1600Hz)
	PWMInit(0x60);
	setPWMFreq(1600);
	
	printf("Motor HAT initialized\n");
}

/*
Initialize all motors to released state.
This ensures clean state on startup.
*/
void initMotors() {
	int i;

	printf("Initializing motors...\n");

	for (i = 0; i < 2; i++) {
		motors[i].pwm = 0;
		motors[i].in1 = 0;
		motors[i].in2 = 0;
		run(RELEASE, i + 1);  // Release each motor (1-indexed)
	}

	printf("All motors released (initialized)\n");
}

/*
Run a motor with specified command.
Parameters:
- command: FORWARD, BACKWARD, BRAKE, or RELEASE
- motorID: Motor number 1-2

This function sets the direction control pins (IN1, IN2) to execute
the motor command. The PWM channel controls speed.

Motor pin mapping (from MotorHat.h structure):
- Motor 1: PWM=8, IN1=10, IN2=9
- Motor 2: PWM=13, IN1=11, IN2=12
*/
void run(unsigned char command, unsigned char motorID) {
	unsigned char motorIndex = motorID - 1;  // Convert 1-indexed to 0-indexed
	int pwm_channel, in1_channel, in2_channel;
	int pwm_value;

	if (motorIndex >= 2) {
		printf("Error: Invalid motor ID %d (valid range 1-2)\n", motorID);
		return;
	}
	
	// Map motor ID to PWM channels (these are the PWM output channels)
	switch(motorID) {
		case 1:  // Motor 1
			pwm_channel = 8;
			in1_channel = 9;
			in2_channel = 10;
			break;
		case 2:  // Motor 2
			pwm_channel = 13;
			in1_channel = 11;
			in2_channel = 12;
			break;
		default:
			printf("Error: Invalid motor ID\n");
			return;
	}
	
	// Get motor speed from stored value
	pwm_value = motors[motorIndex].pwm;
	
	// Convert 0-255 speed to 12-bit PWM range (0-4095)
	int pwm_12bit = (pwm_value * 16);  // 255 * 16 = 4080 ≈ 4095
	
	printf("Motor %d: ", motorID);
	
	switch(command) {
		case FORWARD:
			printf("FORWARD (speed=%d, PWM=%d on channel %d)\n", pwm_value, pwm_12bit, pwm_channel);
			motors[motorIndex].in1 = 0;
			motors[motorIndex].in2 = 1;
			setPin(in1_channel, 0);  // IN1 high
			setPin(in2_channel, 1);  // IN2 low
			setPWM(pwm_channel, 0, pwm_12bit);  // Set speed
			break;
			
		case BACKWARD:
			printf("BACKWARD (speed=%d, PWM=%d on channel %d)\n", pwm_value, pwm_12bit, pwm_channel);
			motors[motorIndex].in1 = 1;
			motors[motorIndex].in2 = 0;
			setPin(in1_channel, 1);  // IN1 low
			setPin(in2_channel, 0);  // IN2 high
			setPWM(pwm_channel, 0, pwm_12bit);  // Set speed
			break;
			
		case BRAKE:
			printf("BRAKE\n");
			motors[motorIndex].in1 = 1;
			motors[motorIndex].in2 = 1;
			setPin(in1_channel, 1);  // IN1 high
			setPin(in2_channel, 1);  // IN2 high
			setPWM(pwm_channel, 0, 0);  // No PWM (full brake)
			break;
			
		case RELEASE:
			printf("RELEASE\n");
			motors[motorIndex].in1 = 0;
			motors[motorIndex].in2 = 0;
			setPin(in1_channel, 0);  // IN1 low
			setPin(in2_channel, 0);  // IN2 low
			setPWM(pwm_channel, 0, 0);  // No PWM (motor off)
			break;
			
		default:
			printf("Unknown command %d\n", command);
			break;
	}
}
