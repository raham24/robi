#include<stdio.h>
#include<stdlib.h>
#include<bcm2835.h>
#include"Robot.h"
#include"MotorHat.h"

/*
Robot.c - Implementation of robot movement control

This file implements the high-level robot movement abstractions.
It mirrors the Python Robot.py class, providing forward/backward/left/right
movement commands with trim compensation for motor speed imbalance.

The robot uses two DC motors (left and right) and executes movement by
controlling these motors in coordinated patterns.
*/

/*
Apply speed trim compensation to a motor speed value.
Parameters:
- speed: Requested speed 0-255
- trim: Trim offset (-10 to +10 typically)

Returns: Constrained speed value (0-255)
*/
static unsigned char applyTrim(unsigned char speed, int trim) {
	int adjusted = (int)speed + trim;
	
	// Constrain to 0-255 range
	if (adjusted < 0) adjusted = 0;
	if (adjusted > 255) adjusted = 255;
	
	return (unsigned char)adjusted;
}

/*
Initialize a robot with two motors at specified ports.
*/
Robot initRobot(unsigned char left_motor_id, unsigned char right_motor_id, 
                int left_trim, int right_trim) {
	Robot robot;
	
	// Get motor pointers from the global motors array
	// Motors are 1-indexed in user code but 0-indexed in array
	robot.left_motor = &motors[left_motor_id - 1];
	robot.right_motor = &motors[right_motor_id - 1];
	
	robot.left_trim = left_trim;
	robot.right_trim = right_trim;
	
	// Release motors on initialization (ensure clean state)
	run(RELEASE, left_motor_id);
	run(RELEASE, right_motor_id);
	
	return robot;
}

/*
Move robot forward at specified speed.
Both motors move forward with trim-adjusted speeds.
*/
void robotForward(Robot* robot, unsigned char speed) {
	// Apply trim values to get actual motor speeds
	unsigned char left_speed = applyTrim(speed, robot->left_trim);
	unsigned char right_speed = applyTrim(speed, robot->right_trim);

	// Set motor speeds
	robot->left_motor->pwm = left_speed;
	robot->right_motor->pwm = right_speed;

	// Run both motors forward
	run(FORWARD, 1);  // Motor 1 = left
	run(FORWARD, 2);  // Motor 2 = right
}

/*
Move robot backward at specified speed.
Both motors move backward with trim-adjusted speeds.
*/
void robotBackward(Robot* robot, unsigned char speed) {
	// Apply trim values to get actual motor speeds
	unsigned char left_speed = applyTrim(speed, robot->left_trim);
	unsigned char right_speed = applyTrim(speed, robot->right_trim);

	// Set motor speeds
	robot->left_motor->pwm = left_speed;
	robot->right_motor->pwm = right_speed;

	// Run both motors backward
	run(BACKWARD, 1);   // Motor 1 = left
	run(BACKWARD, 2);   // Motor 2 = right
}

/*
Spin robot left (counterclockwise).
Left motor runs backward, right motor runs forward.
This creates rotation around the robot's center.
*/
void robotLeft(Robot* robot, unsigned char speed) {
	// Apply trim values to get actual motor speeds
	unsigned char left_speed = applyTrim(speed, robot->left_trim);
	unsigned char right_speed = applyTrim(speed, robot->right_trim);

	// Set motor speeds
	robot->left_motor->pwm = left_speed;
	robot->right_motor->pwm = right_speed;

	// Spin left: left motor forward, right motor backward
	run(BACKWARD, 1);   // Motor 1 = left motor forward
	run(FORWARD, 2);  // Motor 2 = right motor backward
}

/*
Spin robot right (clockwise).
Left motor runs forward, right motor runs backward.
This creates rotation around the robot's center.
*/
void robotRight(Robot* robot, unsigned char speed) {
	// Apply trim values to get actual motor speeds
	unsigned char left_speed = applyTrim(speed, robot->left_trim);
	unsigned char right_speed = applyTrim(speed, robot->right_trim);

	// Set motor speeds
	robot->left_motor->pwm = left_speed;
	robot->right_motor->pwm = right_speed;

	// Spin right: left motor backward, right motor forward
	run(FORWARD, 1);  // Motor 1 = left motor backward
	run(BACKWARD, 2);   // Motor 2 = right motor forward
}

/*
Stop all robot movement immediately.
Releases both motors, bringing robot to halt.
*/
void robotStop(Robot* robot __attribute__((unused))) {
	run(RELEASE, 1);  // Release motor 1 (left)
	run(RELEASE, 2);  // Release motor 2 (right)
}
